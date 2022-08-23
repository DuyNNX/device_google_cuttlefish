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

#include "host/commands/cvd/instance_database.h"

namespace cuttlefish {
namespace instance_db {

bool InstanceDatabase::HasInstanceGroups() const {
  return !local_instance_groups_.empty();
}

bool InstanceDatabase::RemoveInstanceGroup(LocalInstanceGroupPtr group) {
  if (local_instance_groups_.find(group) == local_instance_groups_.end()) {
    return false;
  }
  local_instance_groups_.erase(group);
  return true;
}

void InstanceDatabase::ClearInstanceGroup() { local_instance_groups_.clear(); }

Result<InstanceDatabase::Set<LocalInstanceGroupPtr>>
InstanceDatabase::FindGroups(const InstanceDatabase::Query& query) {
  const auto& [key, value] = query;
  if (supported_group_search_keys_.find(key) ==
      supported_group_search_keys_.end()) {
    return CF_ERR("The search key "
                  << key << " is not supported for instance group searching");
  }
  auto mem_func_ptr = supported_group_search_keys_[key];
  return {(this->*mem_func_ptr)(value)};
}

Result<const InstanceDatabase::Set<LocalInstanceGroupPtr>>
InstanceDatabase::FindGroups(const InstanceDatabase::Query& query) const {
  const auto& [key, value] = query;
  if (supported_group_search_keys_.find(key) ==
      supported_group_search_keys_.end()) {
    return CF_ERR("The search key "
                  << key << " is not supported for instance group searching");
  }
  auto mem_func_ptr = supported_group_const_search_keys_[key];
  return {(this->*mem_func_ptr)(value)};
}

Result<InstanceDatabase::Set<LocalInstancePtr>> InstanceDatabase::FindInstances(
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

Result<const InstanceDatabase::Set<LocalInstancePtr>>
InstanceDatabase::FindInstances(const InstanceDatabase::Query& query) const {
  const auto& [key, value] = query;
  if (supported_instance_const_search_keys_.find(key) ==
      supported_instance_const_search_keys_.end()) {
    return CF_ERR("The search key "
                  << key
                  << " is not supported for instance instance searching");
  }
  auto mem_func_ptr = supported_instance_const_search_keys_[key];
  return {(this->*mem_func_ptr)(value)};
}

Result<LocalInstanceGroupPtr> InstanceDatabase::TrySearchingOnlyGroup(
    const Query& query) {
  auto instance_groups = CF_EXPECT(FindGroups(query));
  if (instance_groups.size() != 1) {
    return CF_ERR("search by " << query.first << " is expected to return 1 "
                               << " instance group but returned "
                               << instance_groups.size() << " instance groups");
  }
  return {*(instance_groups.begin())};
}

Result<LocalInstanceGroupPtr> InstanceDatabase::TrySearchingOnlyGroup(
    const Query& query) const {
  auto instance_groups = CF_EXPECT(FindGroups(query));
  if (instance_groups.size() != 1) {
    return CF_ERR("search by " << query.first << " is expected to return 1 "
                               << " instance group but returned "
                               << instance_groups.size() << " instance groups");
  }
  return {*(instance_groups.cbegin())};
}

// handler implementations below

Result<InstanceDatabase::Set<LocalInstanceGroupPtr>>
InstanceDatabase::FindGroupsByHome(const std::string& home_dir) {
  Set<LocalInstanceGroupPtr> result;
  for (const auto& group : local_instance_groups_) {
    if (group->HomeDir() == home_dir) {
      CHECK(result.empty()) << "There must be up to one group that has "
                            << home_dir << " as its home directory.";
      result.insert(group);
    }
  }
  return {result};
}

Result<const InstanceDatabase::Set<LocalInstanceGroupPtr>>
InstanceDatabase::FindGroupsByHome(const std::string& home_dir) const {
  Set<LocalInstanceGroupPtr> result;
  for (const auto& group : local_instance_groups_) {
    if (group->HomeDir() == home_dir) {
      CHECK(result.empty()) << "There must be up to one group that has "
                            << home_dir << " as its home directory.";
      result.insert(group);
    }
  }
  return {result};
}

}  // namespace instance_db
}  // namespace cuttlefish
