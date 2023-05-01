//
// Copyright (C) 2023 The Android Open Source Project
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

#pragma once

#include <sys/stat.h>

#include <chrono>
#include <future>
#include <optional>
#include <string>
#include <tuple>
#include <utility>
#include <vector>

#include "common/libs/utils/result.h"
#include "host/libs/config/fetcher_config.h"
#include "host/libs/web/build_api.h"

namespace cuttlefish {
namespace fetch {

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

Result<FetchFlags> GetFlagValues(int argc, char** argv);

Result<BuildApi> GetBuildApi(const BuildApiFlags& flags);

Result<Builds> GetBuildsFromSources(BuildApi& build_api,
                                    const BuildSourceFlags& build_sources);

Result<TargetDirectories> CreateDirectories(
    const std::string& target_directory);

Result<std::tuple<ToExtract, DownloadToRename>> DownloadFiles(
    BuildApi& build_api, const Builds& builds,
    const TargetDirectories& target_directories, const DownloadFlags& flags,
    FetcherConfig& config);

Result<ExtractToRename> ExtractFiles(
    const Builds& builds, const ToExtract& to_extract,
    const TargetDirectories& target_directories, const bool keep_archives,
    FetcherConfig& config, const bool host_package_build_source_empty);

Result<void> RenameFiles(const Builds& builds,
                         const TargetDirectories& target_directories,
                         const DownloadToRename& download_to_rename,
                         const ExtractToRename& extract_to_rename,
                         FetcherConfig& config);

Result<void> SaveConfig(FetcherConfig& config,
                        const std::string& target_directory);

}  // namespace fetch
}  // namespace cuttlefish
