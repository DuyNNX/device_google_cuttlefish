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

#include <future>
#include <iostream>
#include <string>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <curl/curl.h>

#include "common/libs/utils/files.h"
#include "common/libs/utils/result.h"
#include "host/commands/cvd/fetch/fetch_util.h"
#include "host/libs/config/fetcher_config.h"
#include "host/libs/web/build_api.h"

namespace cuttlefish {

Result<void> FetchCvdMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  const fetch::FetchFlags flags = CF_EXPECT(fetch::GetFlagValues(argc, argv));

#ifdef __BIONIC__
  // TODO(schuffelen): Find a better way to deal with tzdata
  setenv("ANDROID_TZDATA_ROOT", "/", /* overwrite */ 0);
  setenv("ANDROID_ROOT", "/", /* overwrite */ 0);
#endif

  std::string fetch_root_directory = AbsolutePath(flags.target_directory);
  curl_global_init(CURL_GLOBAL_DEFAULT);
  {
    BuildApi build_api = CF_EXPECT(fetch::GetBuildApi(flags.build_api_flags));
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
      const fetch::TargetDirectories target_directories =
          CF_EXPECT(fetch::CreateDirectories(build_root_directory));
      const fetch::Builds builds =
          CF_EXPECT(fetch::GetBuildsFromSources(build_api, build_source_flags));
      FetcherConfig config;

      const auto [to_extract, download_to_rename] =
          CF_EXPECT(fetch::DownloadFiles(build_api, builds, target_directories,
                                         download_flags, config));
      const auto extract_to_rename = CF_EXPECT(
          fetch::ExtractFiles(builds, to_extract, target_directories,
                              flags.keep_downloaded_archives, config,
                              build_source_flags.host_package_build == ""));
      CF_EXPECT(fetch::RenameFiles(builds, target_directories,
                                   download_to_rename, extract_to_rename,
                                   config));
      CF_EXPECT(fetch::SaveConfig(config, target_directories.root));
    }
  }
  curl_global_cleanup();
  return {};
}

}  // namespace cuttlefish
