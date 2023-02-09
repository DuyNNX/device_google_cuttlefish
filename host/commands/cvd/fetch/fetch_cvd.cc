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
#include "host/libs/web/install_zip.h"

namespace cuttlefish {
namespace {

const std::string DEFAULT_BRANCH = "aosp-master";
const std::string DEFAULT_BUILD_TARGET = "aosp_cf_x86_64_phone-userdebug";
const std::string HOST_TOOLS = "cvd-host_package.tar.gz";
const std::string OTA_TOOLS = "otatools.zip";
const std::string OTA_TOOLS_DIR = "/otatools";
const std::string INITRAMFS_IMG = "initramfs.img";
const std::string BOOT_IMG = "boot.img";
const std::string VENDOR_BOOT_IMG = "vendor_boot.img";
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

struct BuildSourceFlags {
  std::string default_build = DEFAULT_BRANCH + "/" + DEFAULT_BUILD_TARGET;
  std::string system_build = "";
  std::string kernel_build = "";
  std::string boot_build = "";
  std::string bootloader_build = "";
  std::string otatools_build = "";
};

struct Builds {
  Build default_build;
  std::optional<Build> system;
  std::optional<Build> kernel;
  std::optional<Build> boot;
  std::optional<Build> bootloader;
  std::optional<Build> otatools;
};

struct LogicFlags {
  std::string target_directory = CurrentDirectory();
  std::string boot_artifact = "";
  bool download_img_zip = true;
  bool download_target_files_zip = false;
  bool keep_downloaded_archives = false;
  bool run_next_stage = false;
};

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

Result<std::tuple<BuildSourceFlags, LogicFlags, BuildApiFlags>> GetFlagValues(
    int argc, char** argv) {
  BuildSourceFlags build_source_flags;
  LogicFlags logic_flags;
  BuildApiFlags build_api_flags;
  std::string retry_period_str = "20";
  std::vector<Flag> flags;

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
      GflagsCompatFlag("boot_artifact", logic_flags.boot_artifact)
          .Help("name of the boot image in boot_build"));
  flags.emplace_back(
      GflagsCompatFlag("bootloader_build", build_source_flags.bootloader_build)
          .Help("source for the bootloader target"));
  flags.emplace_back(
      GflagsCompatFlag("otatools_build", build_source_flags.otatools_build)
          .Help("source for the host ota tools"));

  flags.emplace_back(
      GflagsCompatFlag("target_directory", logic_flags.target_directory)
          .Help("Target directory to fetch files into."));
  flags.emplace_back(
      GflagsCompatFlag("download_img_zip", logic_flags.download_img_zip)
          .Help("Whether to fetch the -img-*.zip file."));
  flags.emplace_back(
      GflagsCompatFlag("download_target_files_zip",
                       logic_flags.download_target_files_zip)
          .Help("Whether to fetch the -target_files-*.zip file."));
  flags.emplace_back(GflagsCompatFlag("keep_downloaded_archives",
                                      logic_flags.keep_downloaded_archives)
                         .Help("Keep downloaded zip/tar."));
  flags.emplace_back(
      GflagsCompatFlag("run_next_stage", logic_flags.run_next_stage)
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
  flags.emplace_back(UnexpectedArgumentGuard());

  std::vector<std::string> args =
      ArgsToVec(argc - 1, argv + 1);  // skip argv[0]
  CF_EXPECT(ParseFlags(flags, args), "Could not process command line flags.");

  int retry_period;
  CF_EXPECT(
      android::base::ParseInt(retry_period_str, &retry_period),
      "Unable to parse wait_retry_period as integer: " << retry_period_str);
  build_api_flags.wait_retry_period = std::chrono::seconds(retry_period);

  return {{build_source_flags, logic_flags, build_api_flags}};
}

/** Returns the name of one of the artifact target zip files.
 *
 * For example, for a target "aosp_cf_x86_phone-userdebug" at a build "5824130",
 * the image zip file would be "aosp_cf_x86_phone-img-5824130.zip"
 */
std::string GetBuildZipName(const Build& build, const std::string& name) {
  std::string product =
      std::visit([](auto&& arg) { return arg.product; }, build);
  auto id = std::visit([](auto&& arg) { return arg.id; }, build);
  return product + "-" + name + "-" + id + ".zip";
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

Result<std::vector<std::string>> ProcessHostPackage(
    BuildApi& build_api, const Build& default_build,
    const std::string& target_dir, const bool keep_downloaded_archives) {
  std::string host_tools_path =
      CF_EXPECT(build_api.DownloadFile(default_build, target_dir, HOST_TOOLS));
  std::vector<std::string> host_package_files =
      CF_EXPECT(ExtractArchiveContents(host_tools_path, target_dir,
                                       keep_downloaded_archives));
  CF_EXPECT(!host_package_files.empty(),
            "Could not download host package for " << default_build);
  return host_package_files;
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
  return CF_EXPECT(ArgumentToBuild(build_api, build_source, build_target),
                   "Unable to create build from source ("
                       << build_source << ") and target(" << build_target
                       << ")");
}

Result<Builds> GetBuildsFromSources(BuildApi& build_api,
                                    const BuildSourceFlags& build_sources) {
  auto default_build = CF_EXPECT(GetBuildHelper(
      build_api, build_sources.default_build, DEFAULT_BUILD_TARGET));
  CF_EXPECT(default_build.has_value());
  return {Builds{
      .default_build = default_build.value(),
      .system = CF_EXPECT(GetBuildHelper(build_api, build_sources.system_build,
                                         DEFAULT_BUILD_TARGET)),
      .kernel = CF_EXPECT(
          GetBuildHelper(build_api, build_sources.kernel_build, "kernel")),
      .boot = CF_EXPECT(GetBuildHelper(build_api, build_sources.boot_build,
                                       "gki_x86_64-user")),
      .bootloader = CF_EXPECT(GetBuildHelper(
          build_api, build_sources.bootloader_build, "u-boot_crosvm_x86_64")),
      .otatools = CF_EXPECT(GetBuildHelper(
          build_api, build_sources.otatools_build, DEFAULT_BUILD_TARGET)),
  }};
}

Result<FetcherConfig> CreateAndSaveConfig(
    std::vector<ConfigEntry>& config_files,
    const std::string target_directory) {
  FetcherConfig config;
  config.RecordFlags();
  // Due to constraints of the build system, artifacts intentionally cannot
  // determine their own build id. So it's unclear which build number fetch_cvd
  // itself was built at.
  // https://android.googlesource.com/platform/build/+/979c9f3/Changes.md#build_number
  std::string fetcher_path = target_directory + "/fetcher_config.json";
  config_files.emplace_back(ConfigEntry{.purpose = FileSource::GENERATED,
                                        .build_id = "",
                                        .build_target = "",
                                        .paths = {fetcher_path}});
  for (const ConfigEntry& entry : config_files) {
    CF_EXPECT(config.AddFilesToConfig(entry, target_directory));
  }
  config.SaveToFile(fetcher_path);

  for (const auto& file : config.get_cvd_files()) {
    std::cout << target_directory << "/" << file.second.file_path << "\n";
  }
  std::cout << std::flush;
  return config;
}

Result<void> RunNextStage(int argc, char** argv, const std::string& target_dir,
                          FetcherConfig& config) {
  // Ignore return code. We want to make sure there is no running instance,
  // and stop_cvd will exit with an error code if there is already no running
  // instance.
  Command stop_cmd(target_dir + "/bin/stop_cvd");
  stop_cmd.RedirectStdIO(Subprocess::StdIOChannel::kStdOut,
                         Subprocess::StdIOChannel::kStdErr);
  stop_cmd.Start().Wait();

  // gflags::ParseCommandLineFlags will remove fetch_cvd's flags from this.
  // This depends the remove_flags argument (3rd) is "true".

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
  LOG(INFO) << "Running " << next_stage;
  for (int i = 1; i < argc; i++) {
    LOG(INFO) << argv[i];
    next_stage_argv.push_back(argv[i]);
  }
  next_stage_argv.push_back(nullptr);
  execv(next_stage.c_str(), const_cast<char* const*>(next_stage_argv.data()));
  return CF_ERR("execv returned " << errno << ":" << strerror(errno));
}

}  // namespace

Result<void> FetchCvdMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  gflags::SetUsageMessage(USAGE_MESSAGE);
  const auto [build_source_flags, logic_flags, build_api_flags] =
      CF_EXPECT(GetFlagValues(argc, argv));

#ifdef __BIONIC__
  // TODO(schuffelen): Find a better way to deal with tzdata
  setenv("ANDROID_TZDATA_ROOT", "/", /* overwrite */ 0);
  setenv("ANDROID_ROOT", "/", /* overwrite */ 0);
#endif

  std::vector<ConfigEntry> config_files;
  std::string target_dir = AbsolutePath(logic_flags.target_directory);
  CF_EXPECT(EnsureDirectoryExists(target_dir, RWX_ALL_MODE),
            "Could not create \"" << target_dir << "\": " << strerror(errno));

  curl_global_init(CURL_GLOBAL_DEFAULT);
  {
    BuildApi build_api = GetBuildApi(build_api_flags);
    Builds builds =
        CF_EXPECT(GetBuildsFromSources(build_api, build_source_flags),
                  "Unable to retrieve builds");
    auto [default_id, default_target] =
        GetBuildIdAndTarget(builds.default_build);

    auto process_pkg_ret =
        std::async(std::launch::async, ProcessHostPackage, std::ref(build_api),
                   std::cref(builds.default_build), std::cref(target_dir),
                   std::cref(logic_flags.keep_downloaded_archives));

    if (builds.system.has_value() || builds.kernel.has_value() ||
        builds.otatools.has_value()) {
      Build& ota_build = builds.default_build;
      if (builds.otatools.has_value()) {
        ota_build = builds.otatools.value();
      } else if (builds.system.has_value()) {
        ota_build = builds.system.value();
      }
      std::string ota_tools_path =
          CF_EXPECT(build_api.DownloadFile(ota_build, target_dir, OTA_TOOLS));
      std::string otatools_dir = target_dir + OTA_TOOLS_DIR;
      CF_EXPECT(
          EnsureDirectoryExists(otatools_dir, RWX_ALL_MODE),
          "Could not create \"" << otatools_dir << "\": " << strerror(errno));
      std::vector<std::string> ota_tools_files =
          CF_EXPECT(ExtractArchiveContents(ota_tools_path, otatools_dir));
      CF_EXPECT(!ota_tools_files.empty(),
                "Could not download ota tools for " << ota_build);
      // TODO CJR: used default_build, but should it be whatever the value of
      // ota_build is?
      config_files.emplace_back(
          ConfigEntry{.purpose = FileSource::DEFAULT_BUILD,
                      .build_id = default_id,
                      .build_target = default_target,
                      .paths = ota_tools_files});
    }

    if (logic_flags.download_img_zip) {
      std::string img_zip_name = GetBuildZipName(builds.default_build, "img");
      std::string img_zip_path = CF_EXPECT(build_api.DownloadFile(
          builds.default_build, target_dir, img_zip_name));

      std::vector<std::string> image_files = ExtractImages(
          img_zip_path, target_dir, {}, logic_flags.keep_downloaded_archives);
      CF_EXPECT(!image_files.empty(),
                "Could not download images for " << img_zip_path);
      LOG(INFO) << "Adding img-zip files for default build";
      for (auto& file : image_files) {
        LOG(INFO) << file;
      }
      config_files.emplace_back(
          ConfigEntry{.purpose = FileSource::DEFAULT_BUILD,
                      .build_id = default_id,
                      .build_target = default_target,
                      .paths = image_files});
    }

    if (logic_flags.download_target_files_zip || builds.system.has_value()) {
      std::string default_target_dir = target_dir + "/default";
      CF_EXPECT(EnsureDirectoryExists(default_target_dir),
                "Could not create \"" << default_target_dir
                                      << "\": " << strerror(errno));
      std::string target_files_name =
          GetBuildZipName(builds.default_build, "target_files");
      std::string target_file = CF_EXPECT(build_api.DownloadFile(
          builds.default_build, default_target_dir, target_files_name));
      LOG(INFO) << "Adding target files for default build";
      config_files.emplace_back(
          ConfigEntry{.purpose = FileSource::DEFAULT_BUILD,
                      .build_id = default_id,
                      .build_target = default_target,
                      .paths = {target_file}});
    }

    if (builds.system.has_value()) {
      Build& system_build = builds.system.value();
      std::string system_target_dir = target_dir + "/system";
      CF_EXPECT(EnsureDirectoryExists(system_target_dir),
                "Could not create \"" << system_target_dir
                                      << "\": " << strerror(errno));
      std::string target_files_name =
          GetBuildZipName(system_build, "target_files");
      std::string target_file = CF_EXPECT(build_api.DownloadFile(
          system_build, system_target_dir, target_files_name));
      auto [id, target] = GetBuildIdAndTarget(system_build);
      config_files.emplace_back(ConfigEntry{.purpose = FileSource::SYSTEM_BUILD,
                                            .build_id = id,
                                            .build_target = target,
                                            .paths = {target_file}});

      if (logic_flags.download_img_zip) {
        std::string img_zip_name = GetBuildZipName(system_build, "img");
        std::string img_zip_path = CF_EXPECT(
            build_api.DownloadFile(system_build, target_dir, img_zip_name));

        std::vector<std::string> image_files = ExtractImages(
            img_zip_path, target_dir, {"system.img", "product.img"},
            logic_flags.keep_downloaded_archives);
        // TODO CJR:  I need to consider that downloads can fail and there are
        // fallbacks in
        //  some cases, like this one that previously checked !image_files.ok()
        if (image_files.empty()) {
          LOG(INFO)
              << "Could not find system image for " << system_build
              << "in the img zip. Assuming a super image build, which will "
              << "get the system image from the target zip.";
          CF_EXPECT(ExtractImageAndRename(target_file, target_dir,
                                          "IMAGES/system.img", "system.img"));
          ExtractImageAndRename(target_file, target_dir, "IMAGES/product.img",
                                "product.img");
          ExtractImageAndRename(target_file, target_dir,
                                "IMAGES/system_ext.img", "system_ext.img");
          ExtractImageAndRename(target_file, target_dir,
                                "IMAGES/vbmeta_system.img",
                                "vbmeta_system.img");
          ExtractImageAndRename(target_file, target_dir,
                                "IMAGES/vbmeta_vendor_dlkm.img",
                                "vbmeta_vendor_dlkm.img");
          // TODO CJR:  should decide to track this with a bug or get rid of the
          // comment

          // This should technically add to the config with the produced
          // files, but it will conflict with the ones produced from the default
          // system image and pie doesn't care about the produced file list
          // anyway.
        } else {
          LOG(INFO) << "Adding img-zip files for system build";
          auto [id, target] = GetBuildIdAndTarget(system_build);
          config_files.emplace_back(
              ConfigEntry{.purpose = FileSource::SYSTEM_BUILD,
                          .build_id = id,
                          .build_target = target,
                          .paths = image_files,
                          .override_entry = true});
        }
      }
    }

    if (builds.kernel.has_value()) {
      Build& kernel_build = builds.kernel.value();
      // If the kernel is from an arm/aarch64 build, the artifact will be
      // called Image.
      std::string kernel_filepath = CF_EXPECT(build_api.DownloadFileWithBackup(
          kernel_build, target_dir, "kernel", "bzImage", "Image"));
      std::string target_initramfs_img = CF_EXPECT(
          build_api.DownloadFile(kernel_build, target_dir, INITRAMFS_IMG));
      auto [id, target] = GetBuildIdAndTarget(kernel_build);
      config_files.emplace_back(
          ConfigEntry{.purpose = FileSource::KERNEL_BUILD,
                      .build_id = id,
                      .build_target = target,
                      .paths = {kernel_filepath, target_initramfs_img}});
    }

    if (builds.boot.has_value()) {
      Build& boot_build = builds.boot.value();
      if (logic_flags.boot_artifact != "") {
        // TODO CJR:  see below TODO, this might be okay to fail and fallback
        std::string boot_artifact = CF_EXPECT(build_api.DownloadFile(
            boot_build, target_dir, logic_flags.boot_artifact));
        LOG(INFO) << "Find " << logic_flags.boot_artifact << " in the img zip";
        auto [id, target] = GetBuildIdAndTarget(boot_build);
        config_files.emplace_back(ConfigEntry{.purpose = FileSource::BOOT_BUILD,
                                              .build_id = id,
                                              .build_target = target,
                                              .paths = {boot_artifact},
                                              .override_entry = true});
      } else {
        std::string target_boot = target_dir + "/" + BOOT_IMG;
        std::vector<std::string> boot_artifacts{target_boot};
        std::string img_zip_name = GetBuildZipName(boot_build, "img");
        std::string img_zip = CF_EXPECT(
            build_api.DownloadFile(boot_build, target_dir, img_zip_name));

        // TODO CJR:  can we extract a file by name and it not have that name?
        //  or was this intended for the above logic?
        //
        // hmm, looks like it might have been possible for the download from the
        //  build API to fail but still use the value now stored in
        //  logic_flags.boot_artifact
        // I need to review this a bit more, maybe using BOOT_IMG as the default
        //  for that flag and then considering this covered?
        // apparently we only want to rename if we had to extract the file
        //  from the img_zip via boot_artifact value
        CF_EXPECT(
            ExtractImageAndRename(img_zip, target_dir, BOOT_IMG, BOOT_IMG));

        std::vector<std::string> extracted_vendor_boot =
            ExtractImages(img_zip, target_dir, {VENDOR_BOOT_IMG},
                          logic_flags.keep_downloaded_archives);
        if (!extracted_vendor_boot.empty()) {
          boot_artifacts.push_back(extracted_vendor_boot[0]);
        } else {
          LOG(INFO) << "No " << VENDOR_BOOT_IMG << " in the img zip";
        }

        auto [id, target] = GetBuildIdAndTarget(boot_build);
        config_files.emplace_back(ConfigEntry{.purpose = FileSource::BOOT_BUILD,
                                              .build_id = id,
                                              .build_target = target,
                                              .paths = boot_artifacts,
                                              .override_entry = true});
      }
    }

    auto misc_info_result = build_api.DownloadFile(builds.default_build,
                                                   target_dir, "misc_info.txt");
    if (misc_info_result.ok()) {
      config_files.emplace_back(
          ConfigEntry{.purpose = FileSource::DEFAULT_BUILD,
                      .build_id = default_id,
                      .build_target = default_target,
                      .paths = {misc_info_result.value()},
                      .override_entry = true});
    }

    if (builds.bootloader.has_value()) {
      Build& bootloader_build = builds.bootloader.value();
      // If the bootloader is from an arm/aarch64 build, the artifact will be
      // of filetype bin.
      std::string bootloader_filepath =
          CF_EXPECT(build_api.DownloadFileWithBackup(
              bootloader_build, target_dir, "bootloader", "u-boot.rom",
              "u-boot.bin"));
      auto [id, target] = GetBuildIdAndTarget(bootloader_build);
      config_files.emplace_back(
          ConfigEntry{.purpose = FileSource::BOOTLOADER_BUILD,
                      .build_id = id,
                      .build_target = target,
                      .paths = {bootloader_filepath},
                      .override_entry = true});
    }

    // Wait for ProcessHostPackage to return.
    std::vector<std::string> host_package_files =
        CF_EXPECT(process_pkg_ret.get(), "Could not download host package for "
                                             << builds.default_build);
    config_files.emplace_back(ConfigEntry{.purpose = FileSource::DEFAULT_BUILD,
                                          .build_id = default_id,
                                          .build_target = default_target,
                                          .paths = host_package_files});
  }
  curl_global_cleanup();

  FetcherConfig config =
      CF_EXPECT(CreateAndSaveConfig(config_files, target_dir));

  if (logic_flags.run_next_stage) {
    return RunNextStage(argc, argv, target_dir, config);
  }
  return {};
}

}  // namespace cuttlefish
