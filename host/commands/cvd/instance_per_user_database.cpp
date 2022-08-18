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

#include "host/commands/cvd/instance_per_user_database.h"

#include <utility>

#include <android-base/logging.h>

namespace cuttlefish {
namespace instance_db {

PerUserInstanceDatabasePtr PerUserInstanceDatabase::Create() {
  auto new_per_user_database = new PerUserInstanceDatabase();
  CHECK(new_per_user_database)
      << "operator new failed to create PerUserInstanceDatabase";
  return std::shared_ptr<PerUserInstanceDatabase>(new_per_user_database);
}

std::unordered_set<InstanceGroupRecordPtr>
PerUserInstanceDatabase::ByInstanceNumeridId(const std::string& id_str) const {
  std::unordered_set<InstanceGroupRecordPtr> matching_groups;
  for (const auto& group : instance_groups_) {
    if (!group) {
      LOG(ERROR) << "instance group pointer must not be null "
                 << "in per-user instance database";
      continue;
    }

    auto opt_instance = group->InstanceByNumericId(std::stoi(id_str));
    if (opt_instance) {
      matching_groups.insert(group);
      break;
    }
  }
  return matching_groups;
}

std::unordered_set<InstanceGroupRecordPtr> PerUserInstanceDatabase::ByGroupName(
    const std::string& group_name) const {
  std::unordered_set<InstanceGroupRecordPtr> matching_groups;
  for (const auto& group : instance_groups_) {
    if (!group) {
      LOG(ERROR) << "instance group pointer must not be null "
                 << "in per-user instance database";
      continue;
    }
    if (group_name == group->GroupName()) {
      matching_groups.insert(group);
    }
  }
  return matching_groups;
}

std::unordered_set<InstanceGroupRecordPtr> PerUserInstanceDatabase::ByHomeEnv(
    const std::string& home) const {
  std::unordered_set<InstanceGroupRecordPtr> matching_groups;
  for (const auto& group : instance_groups_) {
    if (!group) {
      LOG(ERROR) << "instance group pointer must not be null "
                 << "in per-user instance database";
      continue;
    }
    if (home == group->HomeDir()) {
      matching_groups.insert(group);
    }
  }
  return matching_groups;
}

}  // namespace instance_db
}  // namespace cuttlefish
