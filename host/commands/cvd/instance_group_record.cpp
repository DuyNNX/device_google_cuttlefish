/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include "host/commands/cvd/instance_group_record.h"

#include <android-base/file.h>
#include <android-base/logging.h>

#include "common/libs/utils/files.h"
#include "host/commands/cvd/instance_database_utils.h"

namespace cuttlefish {
namespace instance_db {

LocalInstanceGroup::LocalInstanceGroup(const std::string& home_dir,
                                       const std::string& host_binaries_dir)
    : home_dir_{home_dir},
      host_binaries_dir_{host_binaries_dir},
      internal_group_name_(GenInternalGroupName()) {}

Result<std::string> LocalInstanceGroup::GetCuttlefishConfigPath(
    const std::string& home) {
  std::string home_realpath;
  if (DirectoryExists(home)) {
    CF_EXPECT(android::base::Realpath(home, &home_realpath));
    static const char kSuffix[] = "/cuttlefish_assembly/cuttlefish_config.json";
    std::string config_path = AbsolutePath(home_realpath + kSuffix);
    if (FileExists(config_path)) {
      return config_path;
    }
  }
  return {};
}

Result<std::string> LocalInstanceGroup::GetCuttlefishConfigPath() const {
  return LocalInstanceGroup::GetCuttlefishConfigPath(HomeDir());
}

std::size_t LocalInstanceGroup::HashCode() const noexcept {
  auto hash_function = std::hash<decltype(home_dir_)>();
  return hash_function(home_dir_);
}

Result<void> LocalInstanceGroup::AddInstance(const int instance_id) {
  if (HasInstance(instance_id)) {
    return CF_ERR("Instance Id " << instance_id << " is taken");
  }
  instances_.emplace(instance_id, internal_group_name_);
  return {};
}

Result<void> LocalInstanceGroup::AddInstance(const LocalInstance& instance) {
  return AddInstance(instance.InstanceId());
}

Result<Set<LocalInstance>> LocalInstanceGroup::Collect(
    std::function<bool(const LocalInstance& instance)> predicate,
    const std::string& search_key_name, const bool is_one_expected) const {
  return instance_db::Collect<LocalInstance>(predicate, search_key_name,
                                             is_one_expected, instances_);
}

Result<Set<LocalInstance>> LocalInstanceGroup::FindById(const int id) const {
  return Collect(
      [id](const LocalInstance& instance) -> bool {
        return instance.InstanceId() == id;
      },
      "id", /* is_one_expected */ true);
}

Result<Set<LocalInstance>> LocalInstanceGroup::FindByName(
    const std::string& name) const {
  return Collect(
      [&name](const LocalInstance& instance) -> bool {
        return instance.Name() == name;
      },
      "name", /* is_one_expected */ true);
}

bool LocalInstanceGroup::HasInstance(const int instance_id) const {
  for (const auto& instance : instances_) {
    if (instance_id == instance.InstanceId()) {
      return true;
    }
  }
  return false;
}

}  // namespace instance_db
}  // namespace cuttlefish
