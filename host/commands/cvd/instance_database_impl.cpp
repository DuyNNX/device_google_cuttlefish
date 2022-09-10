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

#include <algorithm>

#include <android-base/parseint.h>

#include "host/commands/cvd/instance_database_utils.h"
#include "host/commands/cvd/selector_constants.h"

namespace cuttlefish {
namespace instance_db {

void InstanceDatabase::Clear() { local_instance_groups_.clear(); }

Result<void> InstanceDatabase::AddInstanceGroup(
    const std::string& home_dir, const std::string& host_binaries_dir) {
  Query query = {cuttlefish::selector::kHomeField, home_dir};
  auto instance_groups =
      CF_EXPECT(Find<LocalInstanceGroup>(query, group_handlers_));
  if (!instance_groups.empty()) {
    return CF_ERR(home_dir << " is already taken");
  }
  local_instance_groups_.emplace_back(home_dir, host_binaries_dir);
  return {};
}

Result<void> InstanceDatabase::AddInstance(const LocalInstanceGroup& group,
                                           const int id) {
  auto itr = std::find(local_instance_groups_.begin(),
                       local_instance_groups_.end(), group);
  if (itr == local_instance_groups_.end()) {
    return CF_ERR("Group at " << group.HomeDir() << " does not exist "
                              << "inside the Instance Database");
  }
  return itr->AddInstance(id);
}

bool InstanceDatabase::RemoveInstanceGroup(const LocalInstanceGroup& group) {
  auto itr = std::find(local_instance_groups_.begin(),
                       local_instance_groups_.end(), group);
  if (itr == local_instance_groups_.end()) {
    return false;
  }
  local_instance_groups_.erase(itr);
  return true;
}

Result<InstanceDatabase::Set<LocalInstanceGroup>>
InstanceDatabase::FindGroupsByHome(const std::string& home) const {
  return Collect<LocalInstanceGroup>(
      [&home](const LocalInstanceGroup& group) -> bool {
        return group.HomeDir() == home;
      },
      cuttlefish::selector::kHomeField,
      /* is_expected_one */ true, local_instance_groups_);
}

Result<InstanceDatabase::Set<LocalInstanceGroup>>
InstanceDatabase::FindGroupsByName(const std::string& name) const {
  return Collect<LocalInstanceGroup>(
      [&name](const LocalInstanceGroup& group) -> bool {
        return group.GroupName() == name;
      },
      cuttlefish::selector::kGroupNameField,
      /* is_expected_one */ true, local_instance_groups_);
}

Result<InstanceDatabase::Set<LocalInstance>>
InstanceDatabase::FindInstancesById(const std::string& id) const {
  int parsed_int = 0;
  if (!android::base::ParseInt(id, &parsed_int)) {
    return CF_ERR(id << " cannot be converted to an integer");
  }

  auto collector = [parsed_int](const LocalInstanceGroup& group)
      -> Result<std::unordered_set<LocalInstance>> {
    return group.FindById(parsed_int);
  };

  return CollectElements<LocalInstance, LocalInstanceGroup>(
      collector, cuttlefish::selector::kInstanceIdField,
      /* is_one_expected */ true, local_instance_groups_);
}

Result<InstanceDatabase::Set<LocalInstance>>
InstanceDatabase::FindInstancesByName(const Value& name) const {
  auto collector = [name](const LocalInstanceGroup& group)
      -> Result<std::unordered_set<LocalInstance>> {
    return group.FindByName(name);
  };

  return CollectElements<LocalInstance, LocalInstanceGroup>(
      collector, cuttlefish::selector::kInstanceIdField,
      /* is_one_expected */ true, local_instance_groups_);
}

}  // namespace instance_db
}  // namespace cuttlefish
