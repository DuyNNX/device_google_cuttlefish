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

#include <curl/curl.h>

#include <chrono>
#include <fstream>
#include <future>
#include <iostream>
#include <iterator>
#include <optional>
#include <string>
#include <thread>
#include <tuple>
#include <vector>

#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>
#include <gflags/gflags.h>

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
const std::string OTA_TOOLS = "otatools.zip";
const std::string MISC_INFO = "misc_info.txt";
const std::string FETCHER_CONFIG = "fetcher_config.json";
const std::string OTA_TOOLS_DIR = "/otatools";
const std::string SYSTEM_DIR = "/system";
const std::string DEFAULT_DIR = "/default";
const std::string INITRAMFS_IMG = "initramfs.img";
const std::string BOOT_IMG = "boot.img";
const std::string VENDOR_BOOT_IMG = "vendor_boot.img";
const std::string IMAGES_DIR = "IMAGES/";
const std::string TARGET_FILES = "target_files";
const std::string IMG = "img";
const std::string KERNEL = "kernel";
const std::string SYSTEM_IMG = "system.img";
const std::string PRODUCT_IMG = "product.img";
const std::string SYSTEM_EXT_IMG = "system_ext.img";
const std::string VBMETA_SYSTEM_IMG = "vbmeta_system.img";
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

struct BuildApiFlags {
  std::string api_key = "";
  std::string credential_source = "";
  std::chrono::seconds wait_retry_period = std::chrono::seconds(20);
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
};

struct DownloadFlags {
  std::string boot_artifact = "";
  bool download_img_zip = true;
  bool download_target_files_zip = false;
};

struct FetchFlags {
  std::string target_directory = CurrentDirectory();
  bool keep_downloaded_archives = false;
  bool run_next_stage = false;
  BuildApiFlags build_api_flags;
  BuildSourceFlags build_source_flags;
  DownloadFlags download_flags;
};

struct TargetDirectories {
  std::string fetch_root;
  std::string otatools;
  std::string default_target_files;
  std::string system_target_files;
};

struct Builds {
  Build default_build;
  std::optional<Build> system;
  std::optional<Build> kernel;
  std::optional<Build> boot;
  std::optional<Build> bootloader;
  std::optional<Build> otatools;
};

struct ToExtract {
  std::string host_tools_path;
  std::optional<std::string> default_img_zip_path;
  std::optional<std::string> system_target_files;
  std::optional<std::string> otatools_path;
  std::optional<std::string> system_img_zip_path;
  std::optional<std::tuple<std::string, std::string>> boot_img_zip_target;
};

struct DownloadToRename {
  std::optional<std::string> kernel_path;
  std::optional<std::string> bootloader_path;
};

struct ExtractToRename {
  std::optional<std::string> system_img_path;
  std::optional<std::string> product_img_path;
  std::optional<std::string> system_ext_img_path;
  std::optional<std::string> vbmeta_system_img_path;
  std::optional<std::string> boot_img_path;
};

std::vector<Flag> GetFlagsVector(FetchFlags& fetch_flags,
                                 BuildApiFlags& build_api_flags,
                                 BuildSourceFlags& build_source_flags,
                                 DownloadFlags& download_flags,
                                 std::string& retry_period_str) {
  std::vector<Flag> flags;
  flags.emplace_back(
      GflagsCompatFlag("target_directory", fetch_flags.target_directory)
          .Help("Target directory to fetch files into."));
  flags.emplace_back(GflagsCompatFlag("keep_downloaded_archives",
                                      fetch_flags.keep_downloaded_archives)
                         .Help("Keep downloaded zip/tar."));
  flags.emplace_back(
      GflagsCompatFlag("run_next_stage", fetch_flags.run_next_stage)
          .Help("Continue running the device through the next stage."));

  flags.emplace_back(GflagsCompatFlag("api_key", build_api_flags.api_key)
                         .Help("API key ofr the Android Build API"));
  flags.emplace_back(
      GflagsCompatFlag("credential_source", build_api_flags.credential_source)
          .Help("Build API credential source"));
  flags.emplace_back(GflagsCompatFlag("wait_retry_period", retry_period_str)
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
  return flags;
}

Result<std::tuple<FetchFlags, std::vector<std::string>>> GetFlagValues(
    int argc, char** argv) {
  FetchFlags fetch_flags;
  BuildApiFlags build_api_flags;
  BuildSourceFlags build_source_flags;
  DownloadFlags download_flags;
  std::string retry_period_str = "20";
  std::vector<Flag> flags =
      GetFlagsVector(fetch_flags, build_api_flags, build_source_flags,
                     download_flags, retry_period_str);

  std::vector<std::string> args = ArgsToVec(argc - 1, argv + 1);
  CF_EXPECT(ParseFlags(flags, args), "Could not process command line flags.");

  int retry_period;
  CF_EXPECT(
      android::base::ParseInt(retry_period_str, &retry_period),
      "Unable to parse wait_retry_period as integer: " << retry_period_str);
  build_api_flags.wait_retry_period = std::chrono::seconds(retry_period);
  fetch_flags.build_api_flags = build_api_flags;
  fetch_flags.build_source_flags = build_source_flags;
  fetch_flags.download_flags = download_flags;

  return {{fetch_flags, args}};
}

std::unique_ptr<CredentialSource> TryOpenServiceAccountFile(
    HttpClient& http_client, const std::string& path) {
  LOG(VERBOSE) << "Attempting to open service account file \"" << path << "\"";
  Json::CharReaderBuilder builder;
  std::ifstream ifs(path);
  Json::Value content;
  std::string errorMessage;
  if (!Json::parseFromStream(builder, ifs, &content, &errorMessage)) {
    LOG(VERBOSE) << "Could not read config file \"" << path
                 << "\": " << errorMessage;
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

BuildApi GetBuildApi(const BuildApiFlags& flags) {
  auto resolver =
      flags.external_dns_resolver ? GetEntDnsResolve : NameResolver();
  auto curl = HttpClient::CurlClient(resolver);
  auto retrying_http_client = HttpClient::ServerErrorRetryClient(
      *curl, 10, std::chrono::milliseconds(5000));
  std::unique_ptr<CredentialSource> credential_source;
  if (auto crds = TryOpenServiceAccountFile(*curl, flags.credential_source)) {
    credential_source = std::move(crds);
  } else if (flags.credential_source == "gce") {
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
  } else {
    credential_source = FixedCredentialSource::make(flags.credential_source);
  }
  return BuildApi(*retrying_http_client, credential_source.get(),
                  flags.wait_retry_period, flags.api_key);
}

Result<std::optional<Build>> GetBuildHelper(BuildApi& build_api,
                                            const std::string& build_source,
                                            const std::string& build_target) {
  if (build_source == "") {
    return std::nullopt;
  }
  return CF_EXPECT(build_api.ArgumentToBuild(build_source, build_target),
                   "Unable to create build from source ("
                       << build_source << ") and target(" << build_target
                       << ")");
}

Result<Builds> GetBuildsFromSources(BuildApi& build_api,
                                    const BuildSourceFlags& build_sources) {
  auto default_build = CF_EXPECT(GetBuildHelper(
      build_api, build_sources.default_build, DEFAULT_BUILD_TARGET));
  CF_EXPECT(default_build.has_value());
  Builds result = Builds{
      .default_build = default_build.value(),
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
    } else {
      result.otatools = result.default_build;
    }
  }
  return {result};
}

Result<TargetDirectories> CreateDirectories(
    const std::string& fetch_root_directory) {
  TargetDirectories targets = TargetDirectories{
      .fetch_root = fetch_root_directory,
      .otatools = fetch_root_directory + OTA_TOOLS_DIR,
      .default_target_files = fetch_root_directory + DEFAULT_DIR,
      .system_target_files = fetch_root_directory + SYSTEM_DIR};

  for (const auto& path :
       {targets.fetch_root, targets.otatools, targets.default_target_files,
        targets.system_target_files}) {
    CF_EXPECT(EnsureDirectoryExists(path, RWX_ALL_MODE),
              "Could not create \"" << path << "\": " << strerror(errno));
  }
  return {targets};
}

ConfigEntry GetConfigEntry(const Build& build, const FileSource source,
                           const std::vector<std::string>& files,
                           bool override_entry = false) {
  auto [build_id, build_target] = GetBuildIdAndTarget(build);
  return ConfigEntry{.purpose = source,
                     .build_id = build_id,
                     .build_target = build_target,
                     .paths = files,
                     .override_entry = override_entry};
}

Result<std::tuple<ToExtract, DownloadToRename, std::vector<ConfigEntry>>>
DownloadFiles(BuildApi& build_api, const Builds& builds,
              const TargetDirectories& target_directories,
              const DownloadFlags& download_flags) {
  ToExtract to_extract;
  DownloadToRename to_rename;
  std::vector<ConfigEntry> config_entries;

  to_extract.host_tools_path = CF_EXPECT(build_api.DownloadFile(
      builds.default_build, target_directories.fetch_root, HOST_TOOLS));
  Result<std::string> misc_result = build_api.DownloadFile(
      builds.default_build, target_directories.fetch_root, MISC_INFO);
  if (misc_result.ok()) {
    config_entries.push_back(GetConfigEntry(builds.default_build,
                                            FileSource::DEFAULT_BUILD,
                                            {misc_result.value()}));
  }
  if (download_flags.download_img_zip) {
    std::string img_zip_name = GetBuildZipName(builds.default_build, IMG);
    to_extract.default_img_zip_path = CF_EXPECT(build_api.DownloadFile(
        builds.default_build, target_directories.fetch_root, img_zip_name));
  }
  if (download_flags.download_target_files_zip || builds.system.has_value()) {
    std::string target_files_name =
        GetBuildZipName(builds.default_build, TARGET_FILES);
    std::string default_target_files_path = CF_EXPECT(build_api.DownloadFile(
        builds.default_build, target_directories.default_target_files,
        target_files_name));
    config_entries.push_back(GetConfigEntry(builds.default_build,
                                            FileSource::DEFAULT_BUILD,
                                            {default_target_files_path}));
  }

  if (builds.system.has_value()) {
    std::string target_files_name =
        GetBuildZipName(builds.system.value(), TARGET_FILES);
    to_extract.system_target_files = CF_EXPECT(build_api.DownloadFile(
        builds.system.value(), target_directories.system_target_files,
        target_files_name));

    if (download_flags.download_img_zip) {
      std::string img_zip_name = GetBuildZipName(builds.system.value(), IMG);
      Result<std::string> img_zip_result = build_api.DownloadFile(
          builds.system.value(), target_directories.fetch_root, img_zip_name);
      if (img_zip_result.ok()) {
        to_extract.system_img_zip_path = img_zip_result.value();
      }
    }
  }

  if (builds.kernel.has_value()) {
    // If the kernel is from an arm/aarch64 build, the artifact will be called
    // Image
    to_rename.kernel_path = CF_EXPECT(build_api.DownloadFileWithBackup(
        builds.kernel.value(), target_directories.fetch_root, "bzImage",
        "Image"));
    std::string initramfs_img_path = CF_EXPECT(build_api.DownloadFile(
        builds.kernel.value(), target_directories.fetch_root, INITRAMFS_IMG));
    config_entries.push_back(GetConfigEntry(
        builds.kernel.value(), FileSource::KERNEL_BUILD, {initramfs_img_path}));
  }

  // boot
  if (builds.boot.has_value()) {
    std::string boot_img_zip_name = GetBuildZipName(builds.boot.value(), IMG);
    std::string boot_file;
    if (download_flags.boot_artifact != "") {
      boot_file = CF_EXPECT(build_api.DownloadFileWithBackup(
          builds.boot.value(), target_directories.fetch_root,
          download_flags.boot_artifact, boot_img_zip_name));
    } else {
      boot_file = CF_EXPECT(build_api.DownloadFile(
          builds.boot.value(), target_directories.fetch_root,
          boot_img_zip_name));
    }
    // downloaded zip that needs to be extracted
    if (android::base::EndsWith(boot_file, boot_img_zip_name)) {
      std::string extract_target = download_flags.boot_artifact != ""
                                       ? download_flags.boot_artifact
                                       : BOOT_IMG;
      to_extract.boot_img_zip_target = {boot_file, extract_target};
    } else {
      config_entries.push_back(GetConfigEntry(
          builds.boot.value(), FileSource::BOOT_BUILD, {boot_file}));
    }
  }

  if (builds.bootloader.has_value()) {
    // If the bootloader is from an arm/aarch64 build, the artifact will be of
    // filetype bin.
    to_rename.bootloader_path = CF_EXPECT(build_api.DownloadFileWithBackup(
        builds.bootloader.value(), target_directories.fetch_root, "u-boot.rom",
        "u-boot.bin"));
  }

  if (builds.otatools.has_value()) {
    to_extract.otatools_path = CF_EXPECT(build_api.DownloadFile(
        builds.otatools.value(), target_directories.fetch_root, OTA_TOOLS));
  }

  return {{to_extract, to_rename, config_entries}};
}

Result<std::tuple<ExtractToRename, std::vector<ConfigEntry>>> ExtractFiles(
    const Builds& builds, const ToExtract& to_extract,
    const TargetDirectories& target_directories, const bool keep_archives) {
  ExtractToRename to_rename;
  std::vector<ConfigEntry> config_entries;
  std::vector<std::string> host_package_files = CF_EXPECT(
      ExtractArchiveContents(to_extract.host_tools_path,
                             target_directories.fetch_root, keep_archives));
  CF_EXPECT(!host_package_files.empty(),
            "Could not extract host package at " << to_extract.host_tools_path);
  config_entries.push_back(GetConfigEntry(
      builds.default_build, FileSource::DEFAULT_BUILD, host_package_files));

  if (to_extract.default_img_zip_path.has_value()) {
    std::vector<std::string> default_img_zip_contents = CF_EXPECT(
        ExtractArchiveContents(to_extract.default_img_zip_path.value(),
                               target_directories.fetch_root, keep_archives),
        "Could not extract default img zip at "
            << to_extract.default_img_zip_path.value());
    config_entries.push_back(GetConfigEntry(builds.default_build,
                                            FileSource::DEFAULT_BUILD,
                                            default_img_zip_contents));
  }

  if (to_extract.system_img_zip_path.has_value()) {
    Result<std::vector<std::string>> system_img_zip_result = ExtractImages(
        to_extract.system_img_zip_path.value(), target_directories.fetch_root,
        {SYSTEM_IMG, PRODUCT_IMG}, keep_archives);
    if (!system_img_zip_result.ok()) {
      LOG(INFO) << "Could not find system image for "
                << to_extract.system_img_zip_path.value()
                << "in the img zip. Assuming a super image build, which will "
                << "get the system image from the target zip.";
      to_rename.system_img_path = CF_EXPECT(
          ExtractImage(to_extract.system_target_files.value(),
                       target_directories.fetch_root, IMAGES_DIR + SYSTEM_IMG));
      Result<std::string> product_img_result =
          ExtractImage(to_extract.system_target_files.value(),
                       target_directories.fetch_root, IMAGES_DIR + PRODUCT_IMG);
      if (product_img_result.ok()) {
        to_rename.product_img_path = product_img_result.value();
      }
      Result<std::string> system_ext_img_result = ExtractImage(
          to_extract.system_target_files.value(), target_directories.fetch_root,
          IMAGES_DIR + SYSTEM_EXT_IMG);
      if (system_ext_img_result.ok()) {
        to_rename.system_ext_img_path = system_ext_img_result.value();
      }
      Result<std::string> vbmeta_system_img_result = ExtractImage(
          to_extract.system_target_files.value(), target_directories.fetch_root,
          IMAGES_DIR + VBMETA_SYSTEM_IMG);
      if (vbmeta_system_img_result.ok()) {
        to_rename.vbmeta_system_img_path = vbmeta_system_img_result.value();
      }
    }
  }

  if (to_extract.boot_img_zip_target.has_value()) {
    const auto [boot_img_zip_path, boot_extract_target] =
        to_extract.boot_img_zip_target.value();
    to_rename.boot_img_path = CF_EXPECT(ExtractImage(
        boot_img_zip_path, target_directories.fetch_root, boot_extract_target));
    Result<std::string> vendor_boot_img_result =
        ExtractImage(boot_img_zip_path, target_directories.fetch_root,
                     VENDOR_BOOT_IMG, keep_archives);
    if (vendor_boot_img_result.ok()) {
      config_entries.push_back(
          GetConfigEntry(builds.boot.value(), FileSource::BOOT_BUILD,
                         {vendor_boot_img_result.value()}));
    }
  }

  if (to_extract.otatools_path.has_value()) {
    std::vector<std::string> ota_tools_files = CF_EXPECT(ExtractArchiveContents(
        to_extract.otatools_path.value(), target_directories.otatools));
    CF_EXPECT(
        !ota_tools_files.empty(),
        "Could not extract ota tools at " << to_extract.otatools_path.value());
    config_entries.push_back(GetConfigEntry(
        builds.otatools.value(), FileSource::DEFAULT_BUILD, ota_tools_files));
  }
  return {{to_rename, config_entries}};
}

Result<std::vector<ConfigEntry>> RenameFiles(
    const Builds& builds, const DownloadToRename& download_to_rename,
    const ExtractToRename& extract_to_rename,
    const std::string& target_directory) {
  std::vector<ConfigEntry> config_entries;
  if (download_to_rename.kernel_path.has_value()) {
    std::string kernel_path =
        CF_EXPECT(Rename(download_to_rename.kernel_path.value(),
                         target_directory + "/" + KERNEL));
    config_entries.push_back(GetConfigEntry(
        builds.kernel.value(), FileSource::KERNEL_BUILD, {kernel_path}));
  }
  if (download_to_rename.bootloader_path.has_value()) {
    std::string bootloader_path =
        CF_EXPECT(Rename(download_to_rename.bootloader_path.value(),
                         target_directory + "/bootloader"));
    config_entries.push_back(GetConfigEntry(builds.bootloader.value(),
                                            FileSource::BOOTLOADER_BUILD,
                                            {bootloader_path}));
  }
  if (extract_to_rename.system_img_path.has_value()) {
    std::string system_img_path =
        CF_EXPECT(Rename(extract_to_rename.system_img_path.value(),
                         target_directory + "/" + SYSTEM_IMG));
    config_entries.push_back(GetConfigEntry(
        builds.system.value(), FileSource::SYSTEM_BUILD, {system_img_path}));
  }
  if (extract_to_rename.product_img_path.has_value()) {
    std::string product_img_path =
        CF_EXPECT(Rename(extract_to_rename.product_img_path.value(),
                         target_directory + "/" + PRODUCT_IMG));
    config_entries.push_back(GetConfigEntry(
        builds.system.value(), FileSource::SYSTEM_BUILD, {product_img_path}));
  }
  if (extract_to_rename.system_ext_img_path.has_value()) {
    std::string system_ext_img_path =
        CF_EXPECT(Rename(extract_to_rename.system_ext_img_path.value(),
                         target_directory + "/" + SYSTEM_EXT_IMG));
    config_entries.push_back(GetConfigEntry(builds.system.value(),
                                            FileSource::SYSTEM_BUILD,
                                            {system_ext_img_path}));
  }
  if (extract_to_rename.vbmeta_system_img_path.has_value()) {
    std::string vbmeta_system_img_path =
        CF_EXPECT(Rename(extract_to_rename.vbmeta_system_img_path.value(),
                         target_directory + "/" + VBMETA_SYSTEM_IMG));
    config_entries.push_back(GetConfigEntry(builds.system.value(),
                                            FileSource::SYSTEM_BUILD,
                                            {vbmeta_system_img_path}));
  }
  if (extract_to_rename.boot_img_path.has_value()) {
    std::string boot_img_path =
        CF_EXPECT(Rename(extract_to_rename.boot_img_path.value(),
                         target_directory + "/" + BOOT_IMG));
    config_entries.push_back(GetConfigEntry(
        builds.boot.value(), FileSource::BOOT_BUILD, {boot_img_path}));
  }

  return {config_entries};
}

Result<FetcherConfig> CreateAndSaveConfig(
    const std::string target_directory,
    const std::vector<ConfigEntry>& download_config_entries,
    const std::vector<ConfigEntry>& extract_config_entries,
    const std::vector<ConfigEntry>& rename_config_entries) {
  FetcherConfig config;
  config.RecordFlags();
  // Due to constraints of the build system, artifacts intentionally cannot
  // determine their own build id. So it's unclear which build number fetch_cvd
  // itself was built at.
  // https://android.googlesource.com/platform/build/+/979c9f3/Changes.md#build_number
  std::string fetcher_path = target_directory + "/" + FETCHER_CONFIG;
  for (const std::vector<ConfigEntry>& collection :
       {download_config_entries, extract_config_entries,
        rename_config_entries}) {
    for (const ConfigEntry& entry : collection) {
      CF_EXPECT(config.AddFilesToConfig(entry, target_directory));
    }
  }
  config.AddFilesToConfig(ConfigEntry{.purpose = FileSource::GENERATED,
                                      .build_id = "",
                                      .build_target = "",
                                      .paths = {fetcher_path}},
                          target_directory);
  config.SaveToFile(fetcher_path);

  for (const auto& file : config.get_cvd_files()) {
    std::cout << target_directory << "/" << file.second.file_path << "\n";
  }
  std::cout << std::flush;
  return config;
}

Result<void> RunNextStage(const std::vector<std::string>& remaining_args,
                          const std::string& target_dir,
                          FetcherConfig& config) {
  // Ignore return code. We want to make sure there is no running instance,
  // and stop_cvd will exit with an error code if there is already no running
  // instance.
  Command stop_cmd(target_dir + "/bin/stop_cvd");
  stop_cmd.RedirectStdIO(Subprocess::StdIOChannel::kStdOut,
                         Subprocess::StdIOChannel::kStdErr);
  stop_cmd.Start().Wait();

  auto filelist_fd = SharedFD::MemfdCreate("files_list");
  CF_EXPECT(filelist_fd->IsOpen(),
            "MemfdCreate failed: " << filelist_fd->StrError());

  for (const auto& file : config.get_cvd_files()) {
    std::string file_entry = file.second.file_path + "\n";
    auto chars_written =
        filelist_fd->Write(file_entry.c_str(), file_entry.size());
    if (chars_written != file_entry.size()) {
      return CF_ERR("Unable to write entry to file list. Expected to write "
                    << file_entry.size() << " but wrote " << chars_written
                    << ". " << filelist_fd->StrError() << " ("
                    << filelist_fd->GetErrno() << ")");
    }
  }
  CF_EXPECT(filelist_fd->LSeek(0, SEEK_SET) == 0, filelist_fd->StrError());

  CF_EXPECT(filelist_fd->UNMANAGED_Dup2(0) == 0,
            "Unable to set file list to stdin. " << filelist_fd->StrError());

  // TODO(b/139199114): Go into assemble_cvd when the interface is stable and
  // implemented.

  std::string next_stage = target_dir + "/bin/launch_cvd";
  std::vector<const char*> next_stage_argv = {"launch_cvd"};
  for (const auto& arg : remaining_args) {
    LOG(INFO) << arg;
    next_stage_argv.push_back(arg.c_str());
  }
  next_stage_argv.push_back(nullptr);

  LOG(INFO) << "Running " << next_stage;
  execv(next_stage.c_str(), const_cast<char* const*>(next_stage_argv.data()));
  return CF_ERR("execv returned " << errno << ":" << strerror(errno));
}

}  // namespace

Result<void> FetchCvdMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  gflags::SetUsageMessage(USAGE_MESSAGE);
  const auto [fetch_flags, remaining_args] =
      CF_EXPECT(GetFlagValues(argc, argv));

#ifdef __BIONIC__
  // TODO(schuffelen): Find a better way to deal with tzdata
  setenv("ANDROID_TZDATA_ROOT", "/", /* overwrite */ 0);
  setenv("ANDROID_ROOT", "/", /* overwrite */ 0);
#endif

  const std::string fetch_root_directory =
      AbsolutePath(fetch_flags.target_directory);
  curl_global_init(CURL_GLOBAL_DEFAULT);
  {
    BuildApi build_api = GetBuildApi(fetch_flags.build_api_flags);
    const Builds builds = CF_EXPECT(
        GetBuildsFromSources(build_api, fetch_flags.build_source_flags),
        "Unable to retrieve builds");

    std::string target_directory = fetch_root_directory;
    const TargetDirectories target_directories =
        CF_EXPECT(CreateDirectories(target_directory));
    const auto [to_extract, download_to_rename, download_config_entries] =
        CF_EXPECT(DownloadFiles(build_api, builds, target_directories,
                                fetch_flags.download_flags));
    const auto [extract_to_rename, extract_config_entries] =
        CF_EXPECT(ExtractFiles(builds, to_extract, target_directories,
                               fetch_flags.keep_downloaded_archives));
    const auto rename_config_entries =
        CF_EXPECT(RenameFiles(builds, download_to_rename, extract_to_rename,
                              target_directories.fetch_root));
    FetcherConfig config = CF_EXPECT(CreateAndSaveConfig(
        target_directories.fetch_root, download_config_entries,
        extract_config_entries, rename_config_entries));

    if (fetch_flags.run_next_stage) {
      return RunNextStage(remaining_args, fetch_root_directory, config);
    }
  }
  curl_global_cleanup();

  return {};
}

}  // namespace cuttlefish
