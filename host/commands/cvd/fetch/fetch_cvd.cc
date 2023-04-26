//
// Copyright (C) 2019 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "host/commands/cvd/fetch/fetch_cvd.h"

#include <sys/stat.h>

#include <chrono>
#include <fstream>
#include <functional>
#include <future>
#include <iostream>
#include <iterator>
#include <memory>
#include <optional>
#include <string>
#include <thread>
#include <tuple>
#include <utility>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <curl/curl.h>
#include <gflags/gflags.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/archive.h"
#include "common/libs/utils/environment.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/result.h"
#include "common/libs/utils/subprocess.h"
#include "host/libs/config/fetcher_config.h"
#include "host/libs/web/build_api.h"
#include "host/libs/web/credential_source.h"

namespace cuttlefish {
namespace {

const std::string DEFAULT_BRANCH = "aosp-master";
const std::string DEFAULT_BUILD_TARGET = "aosp_cf_x86_64_phone-userdebug";
const std::string HOST_TOOLS = "cvd-host_package.tar.gz";
const std::string KERNEL = "kernel";
const std::string OTA_TOOLS = "otatools.zip";
const std::string OTA_TOOLS_DIR = "/otatools/";
const std::string DEFAULT_DIR = "/default";
const std::string SYSTEM_DIR = "/system";
const int DEFAULT_RETRY_PERIOD = 20;
const std::string USAGE_MESSAGE =
    "<flags>\n"
    "\n"
    "\"*_build\" flags accept values in the following format:\n"
    "\"branch/build_target\" - latest build of \"branch\" for "
    "\"build_target\"\n"
    "\"build_id/build_target\" - build \"build_id\" for \"build_target\"\n"
    "\"branch\" - latest build of \"branch\" for "
    "\"aosp_cf_x86_phone-userdebug\"\n"
    "\"build_id\" - build \"build_id\" for \"aosp_cf_x86_phone-userdebug\"\n";
const mode_t RWX_ALL_MODE = S_IRWXU | S_IRWXG | S_IRWXO;
const bool OVERRIDE_ENTRIES = true;

struct BuildApiFlags {
  std::string api_key = "";
  std::string credential_source = "";
  std::chrono::seconds wait_retry_period =
      std::chrono::seconds(DEFAULT_RETRY_PERIOD);
  bool external_dns_resolver =
#ifdef __BIONIC__
      true;
#else
      false;
#endif
};

struct BuildSourceFlags {
  std::string default_build = DEFAULT_BRANCH + "/" + DEFAULT_BUILD_TARGET;
  std::string system_build = "";
  std::string kernel_build = "";
  std::string boot_build = "";
  std::string bootloader_build = "";
  std::string otatools_build = "";
  std::string host_package_build = "";
};

struct DownloadFlags {
  std::string boot_artifact = "";
  bool download_img_zip = true;
  bool download_target_files_zip = false;
};

struct FetchFlags {
  std::string target_directory = "";
  bool keep_downloaded_archives = false;
  bool helpxml = false;
  BuildApiFlags build_api_flags;
  std::vector<std::tuple<BuildSourceFlags, DownloadFlags>> build_target_flags;
};

struct Builds {
  Build default_build;
  Build host_package;
  std::optional<Build> system;
  std::optional<Build> kernel;
  std::optional<Build> boot;
  std::optional<Build> bootloader;
  std::optional<Build> otatools;
};

struct TargetDirectories {
  std::string root;
  std::string otatools;
  std::string default_target_files;
  std::string system_target_files;
};

struct DownloadFutures {
  std::future<Result<void>> host_package;
  std::future<Result<std::optional<std::string>>> misc_info;
  std::future<Result<void>> otatools;
  std::future<Result<void>> default_img_zip;
  std::future<Result<std::string>> default_target_files;
  std::future<Result<std::string>> system_target_files;
  std::future<Result<std::optional<std::string>>> boot_img;
  std::future<Result<std::optional<std::string>>> initramfs_img;
  std::future<Result<void>> bootloader;
};

struct ToExtract {
  std::string host_tools;
  std::optional<std::string> default_img_zip;
  std::optional<std::string> otatools;
  std::optional<std::string> system_target_files;
  std::optional<std::string> system_img_zip;
  std::optional<std::pair<std::string, std::string>> boot_img_zip_target;
};

struct DownloadToRename {
  std::optional<std::string> kernel;
  std::optional<std::string> bootloader;
};

struct ExtractToRename {
  std::optional<std::string> system_img;
  std::optional<std::string> product_img;
  std::optional<std::string> system_ext_img;
  std::optional<std::string> vbmeta_system_img;
  std::optional<std::string> boot_img;
};

std::vector<Flag> GetFlagsVector(FetchFlags& fetch_flags,
                                 BuildApiFlags& build_api_flags,
                                 BuildSourceFlags& build_source_flags,
                                 DownloadFlags& download_flags,
                                 int& retry_period, std::string& directory) {
  std::vector<Flag> flags;
  flags.emplace_back(
      GflagsCompatFlag("directory", directory)
          .Help("Target directory to fetch files into. (deprecated)"));
  flags.emplace_back(
      GflagsCompatFlag("target_directory", fetch_flags.target_directory)
          .Help("Target directory to fetch files into."));
  flags.emplace_back(GflagsCompatFlag("keep_downloaded_archives",
                                      fetch_flags.keep_downloaded_archives)
                         .Help("Keep downloaded zip/tar."));

  flags.emplace_back(GflagsCompatFlag("api_key", build_api_flags.api_key)
                         .Help("API key ofr the Android Build API"));
  flags.emplace_back(
      GflagsCompatFlag("credential_source", build_api_flags.credential_source)
          .Help("Build API credential source"));
  flags.emplace_back(GflagsCompatFlag("wait_retry_period", retry_period)
                         .Help("Retry period for pending builds given in "
                               "seconds. Set to 0 to not wait."));
  flags.emplace_back(
      GflagsCompatFlag("external_dns_resolver",
                       build_api_flags.external_dns_resolver)
          .Help("Use an out-of-process mechanism to resolve DNS queries"));

  flags.emplace_back(
      GflagsCompatFlag("default_build", build_source_flags.default_build)
          .Help("source for the cuttlefish build to use (vendor.img + host)"));
  flags.emplace_back(
      GflagsCompatFlag("system_build", build_source_flags.system_build)
          .Help("source for system.img and product.img"));
  flags.emplace_back(
      GflagsCompatFlag("kernel_build", build_source_flags.kernel_build)
          .Help("source for the kernel or gki target"));
  flags.emplace_back(
      GflagsCompatFlag("boot_build", build_source_flags.boot_build)
          .Help("source for the boot or gki target"));
  flags.emplace_back(
      GflagsCompatFlag("bootloader_build", build_source_flags.bootloader_build)
          .Help("source for the bootloader target"));
  flags.emplace_back(
      GflagsCompatFlag("otatools_build", build_source_flags.otatools_build)
          .Help("source for the host ota tools"));
  flags.emplace_back(GflagsCompatFlag("host_package_build",
                                      build_source_flags.host_package_build)
                         .Help("source for the host cvd tools"));

  flags.emplace_back(
      GflagsCompatFlag("boot_artifact", download_flags.boot_artifact)
          .Help("name of the boot image in boot_build"));
  flags.emplace_back(
      GflagsCompatFlag("download_img_zip", download_flags.download_img_zip)
          .Help("Whether to fetch the -img-*.zip file."));
  flags.emplace_back(
      GflagsCompatFlag("download_target_files_zip",
                       download_flags.download_target_files_zip)
          .Help("Whether to fetch the -target_files-*.zip file."));

  flags.emplace_back(UnexpectedArgumentGuard());
  flags.emplace_back(HelpFlag(flags, USAGE_MESSAGE));
  flags.emplace_back(
      HelpXmlFlag(flags, std::cout, fetch_flags.helpxml, USAGE_MESSAGE));
  return flags;
}

Result<FetchFlags> GetFlagValues(int argc, char** argv) {
  FetchFlags fetch_flags;
  BuildApiFlags build_api_flags;
  BuildSourceFlags build_source_flags;
  DownloadFlags download_flags;
  int retry_period = DEFAULT_RETRY_PERIOD;
  std::string directory = "";

  std::vector<Flag> flags =
      GetFlagsVector(fetch_flags, build_api_flags, build_source_flags,
                     download_flags, retry_period, directory);
  std::vector<std::string> args = ArgsToVec(argc - 1, argv + 1);
  CF_EXPECT(ParseFlags(flags, args), "Could not process command line flags.");

  build_api_flags.wait_retry_period = std::chrono::seconds(retry_period);
  if (directory != "") {
    LOG(ERROR) << "Please use --target_directory instead of --directory";
    if (fetch_flags.target_directory == "") {
      fetch_flags.target_directory = directory;
    }
  } else {
    if (fetch_flags.target_directory == "") {
      fetch_flags.target_directory = CurrentDirectory();
    }
  }

  fetch_flags.build_api_flags = build_api_flags;
  fetch_flags.build_target_flags.emplace_back(build_source_flags,
                                              download_flags);
  return {fetch_flags};
}

std::unique_ptr<CredentialSource> TryParseServiceAccount(
    HttpClient& http_client, const std::string& file_content) {
  Json::Reader reader;
  Json::Value content;
  if (!reader.parse(file_content, content)) {
    // Don't log the actual content of the file since it could be the actual
    // access token.
    LOG(VERBOSE) << "Could not parse credential file as Service Account";
    return {};
  }
  static constexpr char BUILD_SCOPE[] =
      "https://www.googleapis.com/auth/androidbuild.internal";
  auto result = ServiceAccountOauthCredentialSource::FromJson(
      http_client, content, BUILD_SCOPE);
  if (!result.ok()) {
    LOG(VERBOSE) << "Failed to load service account json file: \n"
                 << result.error().Trace();
    return {};
  }
  return std::unique_ptr<CredentialSource>(
      new ServiceAccountOauthCredentialSource(std::move(*result)));
}

Result<BuildApi> GetBuildApi(const BuildApiFlags& flags) {
  auto resolver =
      flags.external_dns_resolver ? GetEntDnsResolve : NameResolver();
  std::unique_ptr<HttpClient> curl = HttpClient::CurlClient(resolver);
  std::unique_ptr<HttpClient> retrying_http_client =
      HttpClient::ServerErrorRetryClient(*curl, 10,
                                         std::chrono::milliseconds(5000));
  std::unique_ptr<CredentialSource> credential_source;
  if (flags.credential_source == "gce") {
    credential_source =
        GceMetadataCredentialSource::make(*retrying_http_client);
  } else if (flags.credential_source == "") {
    std::string file = StringFromEnv("HOME", ".") + "/.acloud_oauth2.dat";
    LOG(VERBOSE) << "Probing acloud credentials at " << file;
    if (FileExists(file)) {
      std::ifstream stream(file);
      auto attempt_load =
          RefreshCredentialSource::FromOauth2ClientFile(*curl, stream);
      if (attempt_load.ok()) {
        credential_source.reset(
            new RefreshCredentialSource(std::move(*attempt_load)));
      } else {
        LOG(VERBOSE) << "Failed to load acloud credentials: "
                     << attempt_load.error().Trace();
      }
    } else {
      LOG(INFO) << "\"" << file << "\" missing, running without credentials";
    }
  } else if (!FileExists(flags.credential_source)) {
    // If the parameter doesn't point to an existing file it must be the
    // credentials.
    credential_source = FixedCredentialSource::make(flags.credential_source);
  } else {
    // Read the file only once in case it's a pipe.
    LOG(VERBOSE) << "Attempting to open credentials file \"" << flags.credential_source << "\"";
    auto file = SharedFD::Open(flags.credential_source, O_RDONLY);
    CF_EXPECT(file->IsOpen(), "Failed to open credential_source file: " << file->StrError());
    std::string file_content;
    auto size = ReadAll(file, &file_content);
    CF_EXPECT(size >= 0, "Failed to read credentials file: " << file->StrError());
    if (auto crds = TryParseServiceAccount(*curl, file_content)) {
      credential_source = std::move(crds);
    } else {
      credential_source = FixedCredentialSource::make(file_content);
    }
  }

  return BuildApi(std::move(retrying_http_client), std::move(curl),
                  std::move(credential_source), flags.api_key,
                  flags.wait_retry_period);
}

Result<std::optional<Build>> GetBuildHelper(BuildApi& build_api,
                                            const std::string& build_source,
                                            const std::string& build_target) {
  if (build_source == "") {
    return std::nullopt;
  }
  return CF_EXPECT(build_api.ArgumentToBuild(build_source, build_target),
                   "Unable to create build from source ("
                       << build_source << ") and target (" << build_target
                       << ")");
}

Result<Builds> GetBuildsFromSources(BuildApi& build_api,
                                    const BuildSourceFlags& build_sources) {
  std::optional<Build> default_build = CF_EXPECT(GetBuildHelper(
      build_api, build_sources.default_build, DEFAULT_BUILD_TARGET));
  CF_EXPECT(default_build.has_value());
  std::optional<Build> host_package = CF_EXPECT(GetBuildHelper(
      build_api, build_sources.host_package_build, DEFAULT_BUILD_TARGET));

  Builds result = Builds{
      .default_build = default_build.value(),
      .host_package = host_package.value_or(result.default_build),
      .system = CF_EXPECT(GetBuildHelper(build_api, build_sources.system_build,
                                         DEFAULT_BUILD_TARGET)),
      .kernel = CF_EXPECT(
          GetBuildHelper(build_api, build_sources.kernel_build, KERNEL)),
      .boot = CF_EXPECT(GetBuildHelper(build_api, build_sources.boot_build,
                                       "gki_x86_64-user")),
      .bootloader = CF_EXPECT(GetBuildHelper(
          build_api, build_sources.bootloader_build, "u-boot_crosvm_x86_64")),
      .otatools = CF_EXPECT(GetBuildHelper(
          build_api, build_sources.otatools_build, DEFAULT_BUILD_TARGET)),
  };

  if (!result.otatools.has_value()) {
    if (result.system.has_value()) {
      result.otatools = result.system.value();
    } else if (result.kernel.has_value()) {
      result.otatools = result.default_build;
    }
  }
  return {result};
}

Result<TargetDirectories> CreateDirectories(
    const std::string& target_directory) {
  TargetDirectories targets =
      TargetDirectories{.root = target_directory,
                        .otatools = target_directory + OTA_TOOLS_DIR,
                        .default_target_files = target_directory + DEFAULT_DIR,
                        .system_target_files = target_directory + SYSTEM_DIR};

  for (const auto& dir_path :
       {targets.root, targets.otatools, targets.default_target_files,
        targets.system_target_files}) {
    CF_EXPECT(EnsureDirectoryExists(dir_path, RWX_ALL_MODE));
  }
  return {targets};
}

Result<void> ProcessDownloadFutures(DownloadFutures& futures,
                                    const Builds& builds,
                                    const TargetDirectories& target_directories,
                                    FetcherConfig& config) {
  const auto [default_build_id, default_build_target] =
      GetBuildIdAndTarget(builds.default_build);
  // futures that will always exist
  CF_EXPECT(futures.host_package.get());
  std::optional<std::string> misc_info = CF_EXPECT(futures.misc_info.get());
  if (misc_info.has_value()) {
    CF_EXPECT(config.AddFilesToConfig(
        FileSource::DEFAULT_BUILD, default_build_id, default_build_target,
        {misc_info.value()}, target_directories.root, OVERRIDE_ENTRIES));
  }

  // conditional futures
  if (futures.otatools.valid()) {
    CF_EXPECT(futures.otatools.get());
  }
  if (futures.default_img_zip.valid()) {
    CF_EXPECT(futures.default_img_zip.get());
  }
  if (futures.default_target_files.valid()) {
    std::string default_target_files =
        CF_EXPECT(futures.default_target_files.get());
    CF_EXPECT(config.AddFilesToConfig(
        FileSource::DEFAULT_BUILD, default_build_id, default_build_target,
        {default_target_files}, target_directories.root));
  }
  if (futures.system_target_files.valid()) {
    std::string system_target_files =
        CF_EXPECT(futures.system_target_files.get());
    const auto [system_id, system_target] =
        GetBuildIdAndTarget(builds.system.value());
    CF_EXPECT(config.AddFilesToConfig(FileSource::SYSTEM_BUILD, system_id,
                                      system_target, {system_target_files},
                                      target_directories.root));
  }
  if (futures.boot_img.valid()) {
    std::optional<std::string> boot_img = CF_EXPECT(futures.boot_img.get());
    if (boot_img.has_value()) {
      const auto [boot_id, boot_target] =
          GetBuildIdAndTarget(builds.boot.value());
      CF_EXPECT(config.AddFilesToConfig(
          FileSource::BOOT_BUILD, boot_id, boot_target, {boot_img.value()},
          target_directories.root, OVERRIDE_ENTRIES));
    }
  }
  if (futures.initramfs_img.valid()) {
    std::optional<std::string> initramfs_img =
        CF_EXPECT(futures.initramfs_img.get());
    if (initramfs_img.has_value()) {
      const auto [kernel_id, kernel_target] =
          GetBuildIdAndTarget(builds.kernel.value());
      CF_EXPECT(config.AddFilesToConfig(FileSource::KERNEL_BUILD, kernel_id,
                                        kernel_target, {initramfs_img.value()},
                                        target_directories.root));
    }
  }
  if (futures.bootloader.valid()) {
    CF_EXPECT(futures.initramfs_img.get());
  }
  return {};
}

Result<std::tuple<ToExtract, DownloadToRename>> DownloadFiles(
    BuildApi& build_api, const Builds& builds,
    const TargetDirectories& target_directories, const DownloadFlags& flags,
    FetcherConfig& config) {
  ToExtract to_extract;
  DownloadToRename to_rename;
  DownloadFutures futures;

  futures.host_package = std::async(
      std::launch::async,
      [&to_extract, &build_api, &builds,
       &target_directories]() -> Result<void> {
        to_extract.host_tools = CF_EXPECT(build_api.DownloadFile(
            builds.host_package, target_directories.root, HOST_TOOLS));
        return {};
      });

  futures.misc_info = std::async(
      std::launch::async,
      [&build_api, &builds,
       &target_directories]() -> Result<std::optional<std::string>> {
        // Some older builds might not have misc_info.txt
        Result<std::string> misc_info_result = build_api.DownloadFile(
            builds.default_build, target_directories.root, "misc_info.txt");
        if (misc_info_result.ok()) {
          return misc_info_result.value();
        }
        return std::nullopt;
      });

  if (builds.otatools.has_value()) {
    futures.otatools = std::async(
        std::launch::async,
        [&to_extract, &build_api, &builds,
         &target_directories]() -> Result<void> {
          to_extract.otatools = CF_EXPECT(build_api.DownloadFile(
              builds.otatools.value(), target_directories.root, OTA_TOOLS));
          return {};
        });
  }

  if (flags.download_img_zip) {
    futures.default_img_zip = std::async(
        std::launch::async,
        [&to_extract, &build_api, &builds,
         &target_directories]() -> Result<void> {
          std::string img_zip_name =
              GetBuildZipName(builds.default_build, "img");
          to_extract.default_img_zip = CF_EXPECT(build_api.DownloadFile(
              builds.default_build, target_directories.root, img_zip_name));
          return {};
        });
  }

  if (builds.system.has_value() || flags.download_target_files_zip) {
    futures.default_target_files = std::async(
        std::launch::async,
        [&build_api, &builds, &target_directories]() -> Result<std::string> {
          std::string target_files_name =
              GetBuildZipName(builds.default_build, "target_files");
          std::string target_files = CF_EXPECT(build_api.DownloadFile(
              builds.default_build, target_directories.default_target_files,
              target_files_name));
          return target_files;
        });
  }

  if (builds.system.has_value()) {
    futures.system_target_files = std::async(
        std::launch::async,
        [&builds, &build_api, &target_directories, &flags,
         &to_extract]() -> Result<std::string> {
          std::string target_files_name =
              GetBuildZipName(builds.system.value(), "target_files");
          std::string system_target_files = CF_EXPECT(build_api.DownloadFile(
              builds.system.value(), target_directories.system_target_files,
              target_files_name));

          if (flags.download_img_zip) {
            std::string system_img_zip_name =
                GetBuildZipName(builds.system.value(), "img");
            Result<std::string> system_img_zip_result = build_api.DownloadFile(
                builds.system.value(), target_directories.root,
                system_img_zip_name);
            if (system_img_zip_result.ok()) {
              to_extract.system_img_zip = system_img_zip_result.value();
            }
            to_extract.system_target_files = system_target_files;
          }
          return system_target_files;
        });
  }

  if (builds.boot.has_value()) {
    futures.boot_img = std::async(
        std::launch::async,
        [&builds, &flags, &build_api, &target_directories,
         &to_extract]() -> Result<std::optional<std::string>> {
          std::string boot_img_zip_name =
              GetBuildZipName(builds.boot.value(), "img");
          std::string boot_img;
          if (flags.boot_artifact != "") {
            boot_img = CF_EXPECT(build_api.DownloadFileWithBackup(
                builds.boot.value(), target_directories.root,
                flags.boot_artifact, boot_img_zip_name));
          } else {
            boot_img = CF_EXPECT(build_api.DownloadFile(builds.boot.value(),
                                                        target_directories.root,
                                                        boot_img_zip_name));
          }
          // downloaded a zip that needs to be extracted
          if (android::base::EndsWith(boot_img, boot_img_zip_name)) {
            std::string extract_target =
                flags.boot_artifact != "" ? flags.boot_artifact : "boot.img";
            to_extract.boot_img_zip_target = {boot_img, extract_target};
          } else {
            return boot_img;
          }
          return std::nullopt;
        });
  }

  if (builds.kernel.has_value()) {
    futures.initramfs_img = std::async(
        std::launch::async,
        [&to_rename, &build_api, &builds,
         &target_directories]() -> Result<std::optional<std::string>> {
          // If the kernel is from an arm/aarch64 build, artifact will be called
          // Image.
          to_rename.kernel = CF_EXPECT(build_api.DownloadFileWithBackup(
              builds.kernel.value(), target_directories.root, "bzImage",
              "Image"));

          // Certain kernel builds do not have corresponding ramdisks.
          Result<std::string> initramfs_img_result = build_api.DownloadFile(
              builds.kernel.value(), target_directories.root, "initramfs.img");
          if (initramfs_img_result.ok()) {
            return initramfs_img_result.value();
          }
          return std::nullopt;
        });
  }

  if (builds.bootloader.has_value()) {
    futures.bootloader = std::async(
        std::launch::async,
        [&to_rename, &build_api, &builds,
         &target_directories]() -> Result<void> {
          // If the bootloader is from an arm/aarch64 build, the artifact will
          // be of filetype bin.
          to_rename.bootloader = CF_EXPECT(build_api.DownloadFileWithBackup(
              builds.bootloader.value(), target_directories.root, "u-boot.rom",
              "u-boot.bin"));
          return {};
        });
  }
  CF_EXPECT(
      ProcessDownloadFutures(futures, builds, target_directories, config));

  return {{to_extract, to_rename}};
}

Result<ExtractToRename> ExtractFiles(
    const Builds& builds, const ToExtract& to_extract,
    const TargetDirectories& target_directories, const bool keep_archives,
    FetcherConfig& config, const bool host_package_build_source_empty) {
  ExtractToRename to_rename;
  const auto [default_build_id, default_build_target] =
      GetBuildIdAndTarget(builds.default_build);

  std::vector<std::string> host_package_files =
      CF_EXPECT(ExtractArchiveContents(to_extract.host_tools,
                                       target_directories.root, keep_archives));
  FileSource host_filesource = FileSource::DEFAULT_BUILD;
  std::string host_id = default_build_id;
  std::string host_target = default_build_target;
  if (!host_package_build_source_empty) {
    host_filesource = FileSource::HOST_PACKAGE_BUILD;
    const auto [id, target] = GetBuildIdAndTarget(builds.host_package);
    host_id = id;
    host_target = target;
  }
  CF_EXPECT(config.AddFilesToConfig(host_filesource, host_id, host_target,
                                    host_package_files,
                                    target_directories.root));

  if (to_extract.otatools.has_value()) {
    std::vector<std::string> ota_tools_files = CF_EXPECT(
        ExtractArchiveContents(to_extract.otatools.value(),
                               target_directories.otatools, keep_archives));
    CF_EXPECT(config.AddFilesToConfig(
        FileSource::DEFAULT_BUILD, default_build_id, default_build_target,
        ota_tools_files, target_directories.root));
  }

  if (to_extract.default_img_zip.has_value()) {
    std::vector<std::string> image_files = CF_EXPECT(
        ExtractArchiveContents(to_extract.default_img_zip.value(),
                               target_directories.root, keep_archives));
    CF_EXPECT(config.AddFilesToConfig(FileSource::DEFAULT_BUILD,
                                      default_build_id, default_build_target,
                                      image_files, target_directories.root));
  }

  Result<std::vector<std::string>> system_extract_result;
  if (to_extract.system_img_zip.has_value()) {
    system_extract_result = ExtractImages(
        to_extract.system_img_zip.value(), target_directories.root,
        {"system.img", "product.img"}, keep_archives);
    if (system_extract_result.ok()) {
      const auto [system_id, system_target] =
          GetBuildIdAndTarget(builds.system.value());
      CF_EXPECT(
          config.AddFilesToConfig(FileSource::SYSTEM_BUILD, system_id,
                                  system_target, system_extract_result.value(),
                                  target_directories.root, OVERRIDE_ENTRIES));
    }
  }
  if (to_extract.system_target_files.has_value() &&
      !system_extract_result.ok()) {
    to_rename.system_img =
        CF_EXPECT(ExtractImage(to_extract.system_target_files.value(),
                               target_directories.root, "IMAGES/system.img"));

    Result<std::string> extracted_product_result =
        ExtractImage(to_extract.system_target_files.value(),
                     target_directories.root, "IMAGES/product.img");
    if (extracted_product_result.ok()) {
      to_rename.product_img = extracted_product_result.value();
    }

    Result<std::string> extracted_system_ext_result =
        ExtractImage(to_extract.system_target_files.value(),
                     target_directories.root, "IMAGES/system_ext.img");
    if (extracted_system_ext_result.ok()) {
      to_rename.system_ext_img = extracted_system_ext_result.value();
    }

    Result<std::string> extracted_vbmeta_system =
        ExtractImage(to_extract.system_target_files.value(),
                     target_directories.root, "IMAGES/vbmeta_system.img");
    if (extracted_vbmeta_system.ok()) {
      to_rename.vbmeta_system_img = extracted_vbmeta_system.value();
    }
  }

  if (to_extract.boot_img_zip_target.has_value()) {
    const auto [boot_img_zip_filepath, extract_target] =
        to_extract.boot_img_zip_target.value();
    std::vector<std::string> boot_files;
    to_rename.boot_img = CF_EXPECT(ExtractImage(
        boot_img_zip_filepath, target_directories.root, extract_target));

    Result<std::string> extracted_vendor_boot_result =
        ExtractImage(boot_img_zip_filepath, target_directories.root,
                     "vendor_boot.img", keep_archives);
    if (extracted_vendor_boot_result.ok()) {
      const auto [boot_id, boot_target] =
          GetBuildIdAndTarget(builds.boot.value());
      CF_EXPECT(
          config.AddFilesToConfig(FileSource::BOOT_BUILD, boot_id, boot_target,
                                  {extracted_vendor_boot_result.value()},
                                  target_directories.root, OVERRIDE_ENTRIES));
    }
  }

  return {to_rename};
}

Result<void> RenameFiles(const Builds& builds,
                         const TargetDirectories& target_directories,
                         const DownloadToRename& download_to_rename,
                         const ExtractToRename& extract_to_rename,
                         FetcherConfig& config) {
  if (download_to_rename.kernel.has_value()) {
    std::string kernel_filepath = target_directories.root + "/kernel";
    CF_EXPECT(RenameFile(download_to_rename.kernel.value(), kernel_filepath));
    const auto [kernel_id, kernel_target] =
        GetBuildIdAndTarget(builds.kernel.value());
    CF_EXPECT(config.AddFilesToConfig(FileSource::KERNEL_BUILD, kernel_id,
                                      kernel_target, {kernel_filepath},
                                      target_directories.root));
  }
  if (download_to_rename.bootloader.has_value()) {
    std::string bootloader_filepath = target_directories.root + "/bootloader";
    RenameFile(download_to_rename.bootloader.value(), bootloader_filepath);
    const auto [bootloader_id, bootloader_target] =
        GetBuildIdAndTarget(builds.bootloader.value());
    CF_EXPECT(config.AddFilesToConfig(
        FileSource::BOOTLOADER_BUILD, bootloader_id, bootloader_target,
        {bootloader_filepath}, target_directories.root, OVERRIDE_ENTRIES));
  }

  if (extract_to_rename.system_img.has_value()) {
    CF_EXPECT(RenameFile(extract_to_rename.system_img.value(),
                         target_directories.root + "/system.img"));
  }
  if (extract_to_rename.product_img.has_value()) {
    CF_EXPECT(RenameFile(extract_to_rename.product_img.value(),
                         target_directories.root + "/product.img"));
  }
  if (extract_to_rename.system_ext_img.has_value()) {
    CF_EXPECT(RenameFile(extract_to_rename.system_ext_img.value(),
                         target_directories.root + "/system_ext.img"));
  }
  if (extract_to_rename.vbmeta_system_img.has_value()) {
    CF_EXPECT(RenameFile(extract_to_rename.vbmeta_system_img.value(),
                         target_directories.root + "/vbmeta_system.img"));
  }
  if (extract_to_rename.boot_img.has_value()) {
    std::string boot_filepath =
        CF_EXPECT(RenameFile(extract_to_rename.boot_img.value(),
                             target_directories.root + "/boot.img"));
    const auto [boot_id, boot_target] =
        GetBuildIdAndTarget(builds.boot.value());
    CF_EXPECT(config.AddFilesToConfig(
        FileSource::BOOT_BUILD, boot_id, boot_target, {boot_filepath},
        target_directories.root, OVERRIDE_ENTRIES));
  }
  return {};
}

Result<void> SaveConfig(FetcherConfig& config,
                        const std::string& target_directory) {
  // Due to constraints of the build system, artifacts intentionally cannot
  // determine their own build id. So it's unclear which build number fetch_cvd
  // itself was built at.
  // https://android.googlesource.com/platform/build/+/979c9f3/Changes.md#build_number
  std::string fetcher_path = target_directory + "/fetcher_config.json";
  CF_EXPECT(config.AddFilesToConfig(FileSource::GENERATED, "", "",
                                    {fetcher_path}, target_directory));
  config.SaveToFile(fetcher_path);

  for (const auto& file : config.get_cvd_files()) {
    std::cout << target_directory << "/" << file.second.file_path << "\n";
  }
  std::cout << std::flush;
  return {};
}

}  // namespace

Result<void> FetchCvdMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  const FetchFlags flags = CF_EXPECT(GetFlagValues(argc, argv));

#ifdef __BIONIC__
  // TODO(schuffelen): Find a better way to deal with tzdata
  setenv("ANDROID_TZDATA_ROOT", "/", /* overwrite */ 0);
  setenv("ANDROID_ROOT", "/", /* overwrite */ 0);
#endif

  std::string fetch_root_directory = AbsolutePath(flags.target_directory);
  curl_global_init(CURL_GLOBAL_DEFAULT);
  {
    BuildApi build_api = CF_EXPECT(GetBuildApi(flags.build_api_flags));
    int i = 1;
    for (const auto& [build_source_flags, download_flags] :
         flags.build_target_flags) {
      std::string build_root_directory = fetch_root_directory;
      // only add subdirectories in the multi-fetch case, to retain legacy
      // behavior for single-fetches
      if (flags.build_target_flags.size() > 1) {
        build_root_directory += "/build_" + std::to_string(i);
        ++i;
      }
      const TargetDirectories target_directories =
          CF_EXPECT(CreateDirectories(build_root_directory));
      const Builds builds =
          CF_EXPECT(GetBuildsFromSources(build_api, build_source_flags));
      FetcherConfig config;

      const auto [to_extract, download_to_rename] = CF_EXPECT(DownloadFiles(
          build_api, builds, target_directories, download_flags, config));
      const auto extract_to_rename =
          CF_EXPECT(ExtractFiles(builds, to_extract, target_directories,
                                 flags.keep_downloaded_archives, config,
                                 build_source_flags.host_package_build == ""));
      CF_EXPECT(RenameFiles(builds, target_directories, download_to_rename,
                            extract_to_rename, config));
      CF_EXPECT(SaveConfig(config, target_directories.root));
    }
  }
  curl_global_cleanup();
  return {};
}

}  // namespace cuttlefish
