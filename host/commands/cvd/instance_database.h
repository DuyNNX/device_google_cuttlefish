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

#pragma once

#include <functional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <utility>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/instance_group_record.h"
#include "host/commands/cvd/instance_record.h"

namespace cuttlefish {
namespace instance_db {

// TODO(kwstephenkim): make this per-user, local instance database
class InstanceDatabase {
 public:
  using Query = std::pair<std::string, std::string>;

  template <typename T>
  using Set = std::unordered_set<T>;

  template <typename K, typename V>
  using Map = std::unordered_map<K, V>;

  InstanceDatabase() {}

  bool HasInstanceGroups() const;
  std::unordered_set<LocalInstanceGroupPtr> LocalInstanceGroups() const {
    return local_instance_groups_;
  }
  void UnsafeAddInstanceGroup(LocalInstanceGroupPtr new_group) {
    local_instance_groups_.insert(new_group);
  }

  // if found, return true and delete it, or return false & No-op
  bool RemoveInstanceGroup(LocalInstanceGroupPtr group);
  void ClearInstanceGroup();

  using ConstGroupQueryHandler = Result<const Set<LocalInstanceGroupPtr>> (
      InstanceDatabase::*)(const std::string&) const;
  using GroupQueryHandler = Result<Set<LocalInstanceGroupPtr>> (
      InstanceDatabase::*)(const std::string&);

  using ConstInstanceQueryHandler = Result<const Set<LocalInstancePtr>> (
      InstanceDatabase::*)(const std::string&) const;
  using InstanceQueryHandler =
      Result<Set<LocalInstancePtr>> (InstanceDatabase::*)(const std::string&);

  Result<Set<LocalInstanceGroupPtr>> FindGroups(const Query& query);
  Result<const Set<LocalInstanceGroupPtr>> FindGroups(const Query& query) const;

  Result<Set<LocalInstancePtr>> FindInstances(const Query& query);
  Result<const Set<LocalInstancePtr>> FindInstances(const Query& query) const;

  Result<LocalInstanceGroupPtr> TrySearchingOnlyGroup(const Query& query);
  Result<LocalInstanceGroupPtr> TrySearchingOnlyGroup(const Query& query) const;

 private:
  Result<Set<LocalInstanceGroupPtr>> FindGroupsByHome(const std::string& home);
  Result<const Set<LocalInstanceGroupPtr>> FindGroupsByHome(
      const std::string& home) const;

  std::unordered_set<LocalInstanceGroupPtr> local_instance_groups_;

  inline static Map<std::string, GroupQueryHandler>
      supported_group_search_keys_ = {
          std::make_pair<std::string, GroupQueryHandler>(
              "home", &InstanceDatabase::FindGroupsByHome)};
  inline static Map<std::string, ConstGroupQueryHandler>
      supported_group_const_search_keys_ = {
          std::make_pair<std::string, ConstGroupQueryHandler>(
              "home", &InstanceDatabase::FindGroupsByHome)};

  inline static Map<std::string, InstanceQueryHandler>
      supported_instance_search_keys_ = {};
  inline static Map<std::string, ConstInstanceQueryHandler>
      supported_instance_const_search_keys_ = {};
};

}  // namespace instance_db
}  // namespace cuttlefish
