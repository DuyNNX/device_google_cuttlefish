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

#include "host/commands/cvd/instance_db.h"

namespace cuttlefish {
namespace instance_db {

bool InstanceDatabase::HasInstanceGroups() const {
  return !local_instance_groups_.empty();
}

InstanceDatabase::Map<std::string, InstanceDatabase::GroupQueryHandler>
    InstanceDatabase::supported_group_search_keys_ = {
        std::make_pair("home", &InstanceDatabase::FindGroupsByHome)};

InstanceDatabase::Map<std::string, InstanceDatabase::InstanceQueryHandler>
    InstanceDatabase::supported_instance_search_keys_ = {
        std::make_pair("instance-id", &InstanceDatabase::FindInstancesById)};

Result<InstanceDatabase::Set<LocalInstanceGroup>> InstanceDatabase::FindGroups(
    const InstanceDatabase::Query& query) {
  const auto& [key, value] = query;
  if (supported_group_search_keys_.find(key) ==
      supported_group_search_keys_.end()) {
    return CF_ERR("The search key "
                  << key << " is not supported for instance group searching");
  }
  auto mem_func_ptr = supported_group_search_keys_[key];
  return {(this->*mem_func_ptr)(value)};
}

Result<InstanceDatabase::Set<LocalInstance>> InstanceDatabase::FindInstances(
    const InstanceDatabase::Query& query) {
  const auto& [key, value] = query;
  if (supported_instance_search_keys_.find(key) ==
      supported_instance_search_keys_.end()) {
    return CF_ERR("The search key "
                  << key
                  << " is not supported for instance instance searching");
  }
  auto mem_func_ptr = supported_instance_search_keys_[key];
  return {(this->*mem_func_ptr)(value)};
}

InstanceDatabase::Set<LocalInstanceGroup> InstanceDatabase::FindGroupsByHome(
    const std::string& home_dir) {
  Set<LocalInstanceGroup> result;
  for (const auto& group : local_instance_groups_) {
    if (group.HomeDir() == home_dir) {
      result.insert(group);
    }
  }
  return result;
}

InstanceDatabase::Set<LocalInstance> InstanceDatabase::FindInstancesById(
    const std::string&) {
  return {};
}

}  // namespace instance_db
}  // namespace cuttlefish
