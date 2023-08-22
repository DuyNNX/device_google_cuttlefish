/*
 * Copyright (C) 2023 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include "host/commands/snapshot_util_cvd/snapshot_taker.h"

#include <cstdlib>
#include <string>

#include <android-base/strings.h>

#include "common/libs/utils/files.h"
#include "common/libs/utils/result.h"
#include "common/libs/utils/users.h"
#include "host/libs/command_util/snapshot_util.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {

Result<void> CreateGuestSnapshotDirs(const CuttlefishConfig& config) {
  const auto instances = config.instances();
  for (const auto& instance : instances) {
    const std::string guest_snapshot_path =
        CF_EXPECT(EmulateAbsolutePath(InputPathForm{
                      .current_working_dir = CurrentDirectory(),
                      .home_dir = CF_EXPECT(SystemWideUserHome()),
                      .path_to_convert = instance.guest_snapshot_dir(),
                      .follow_symlinks = false,
                  }),
                  "Failed to find the canonical path for " +
                      instance.guest_snapshot_dir());
    CF_EXPECTF(EnsureDirectoryExistsAllTheWay(guest_snapshot_path),
               "Failed to mkdir -p \"{}\"", guest_snapshot_path);
  }
  return {};
}

/**
 * cp -r <cuttlefish home dir> <snapshot_path>
 * mkdir -p <snapshot_path>/snapshots
 * write meta info for cvd: i.e. HOME, group name, instance names
 */
Result<void> HandleHostGroupSnapshot(const std::string& path) {
  auto* cuttlefish_home_c_str = getenv("HOME");
  CF_EXPECT(cuttlefish_home_c_str != nullptr,
            "\"HOME\" environment variable must be set.");
  const std::string cuttlefish_home(cuttlefish_home_c_str);

  const std::string snapshot_path = CF_EXPECT(EmulateAbsolutePath(InputPathForm{
      .current_working_dir = CurrentDirectory(),
      .home_dir = CF_EXPECT(SystemWideUserHome()),
      .path_to_convert = path,
      .follow_symlinks = false,
  }));

  auto* cuttlefish_config = CuttlefishConfig::Get();
  CF_EXPECT(cuttlefish_config != nullptr, "Cannot find cuttlefish_config.json");

  const auto cuttlefish_root = cuttlefish_config->root_dir();
  CF_EXPECTF(android::base::StartsWith(cuttlefish_root, cuttlefish_home),
             "Cuttlefish Root directory \"{}\" "
             "is not subdirectory of cuttlefish home \"{}\".",
             cuttlefish_root, cuttlefish_home);

  // cp -r HOME snapshot_path
  CF_EXPECTF(CopyDirectoryRecursively(cuttlefish_home, snapshot_path,
                                      /* delete_dest_dir */ true),
             "\"cp -r {} {} failed.\"", cuttlefish_home, snapshot_path);
}

}  // namespace cuttlefish
