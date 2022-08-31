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

#include <android-base/parseint.h>

namespace cuttlefish {
namespace instance_db {

Result<InstanceDatabase::Set<LocalInstanceGroup>>
InstanceDatabase::FindGroupsByHome(const std::string& home) {
  InstanceDatabase::Set<LocalInstanceGroup> result;
  for (const auto& group : local_instance_groups_) {
    if (group.HomeDir() == home) {
      result.insert(group);
    }
  }
  if (result.size() > 1) {
    return CF_ERR("There must be up to one InstanceGroup per one HOME, "
                  << home);
  }
  return {result};
}

Result<InstanceDatabase::Set<LocalInstanceGroup>>
InstanceDatabase::FindGroupsByHomeConst(const std::string& home) const {
  InstanceDatabase::Set<LocalInstanceGroup> result;
  for (const auto& group : local_instance_groups_) {
    if (group.HomeDir() == home) {
      result.insert(group);
    }
  }
  if (result.size() > 1) {
    return CF_ERR("There must be up to one InstanceGroup per one HOME, "
                  << home);
  }
  return {result};
}

Result<InstanceDatabase::Set<LocalInstance>>
InstanceDatabase::FindInstancesById(const std::string& id) {
  InstanceDatabase::Set<LocalInstance> result;
  int parsed_int = 0;
  if (!android::base::ParseInt(id, &parsed_int)) {
    return CF_ERR(id << " cannot be converted to an integer");
  }
  for (const auto& group : local_instance_groups_) {
    auto instances = CF_EXPECT(group.FindById(parsed_int));
    for (const auto& i : instances) {
      result.insert(i);
    }
  }
  if (result.size() > 1) {
    return CF_ERR("There must be up to one Instance per one ID " << parsed_int);
  }
  return {result};
}

Result<InstanceDatabase::Set<LocalInstance>>
InstanceDatabase::FindInstancesByIdConst(const std::string& id) const {
  InstanceDatabase::Set<LocalInstance> result;
  int parsed_int = 0;
  if (!android::base::ParseInt(id, &parsed_int)) {
    return CF_ERR(id << " cannot be converted to an integer");
  }
  for (const auto& group : local_instance_groups_) {
    auto instances = CF_EXPECT(group.FindById(parsed_int));
    for (const auto& i : instances) {
      result.insert(i);
    }
  }
  if (result.size() > 1) {
    return CF_ERR("There must be up to one Instance per one ID " << parsed_int);
  }
  return {result};
}

}  // namespace instance_db
}  // namespace cuttlefish
