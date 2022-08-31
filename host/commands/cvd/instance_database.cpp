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

#include "host/commands/cvd/selector_constants.h"

namespace cuttlefish {
namespace instance_db {

template <typename T>
void InstanceDatabase::Register(const FieldName& field,
                                ConstHandler<T>&& member_functor,
                                Map<FieldName, ConstHandler<T>>& handler_map) {
  handler_map[field] = std::move(member_functor);
}

InstanceDatabase::InstanceDatabase() {
  Register<LocalInstanceGroup>(
      selector::kHomeField,
      [this](const Value& field_value) -> Result<Set<LocalInstanceGroup>> {
        return FindGroupsByHome(field_value);
      },
      group_handlers_);
  Register<LocalInstance>(
      selector::kInstanceIdField,
      [this](const Value& field_value) -> Result<Set<LocalInstance>> {
        return FindInstancesById(field_value);
      },
      instance_handlers_);
}

bool InstanceDatabase::IsEmpty() const {
  return local_instance_groups_.empty();
}

template <typename T>
Result<Set<T>> InstanceDatabase::Find(
    const Query& query,
    const Map<FieldName, ConstHandler<T>>& handler_map) const {
  static_assert(std::is_same<T, LocalInstance>::value ||
                std::is_same<T, LocalInstanceGroup>::value);
  const auto& [key, value] = query;
  auto itr = handler_map.find(key);
  if (itr == handler_map.end()) {
    return CF_ERR("Handler does not exist for query " << key);
  }
  return (itr->second)(value);
}

Result<Set<LocalInstanceGroup>> InstanceDatabase::FindGroups(
    const Query& query) const {
  return Find<LocalInstanceGroup>(query, group_handlers_);
}

Result<Set<LocalInstance>> InstanceDatabase::FindInstances(
    const Query& query) const {
  return Find<LocalInstance>(query, instance_handlers_);
}

}  // namespace instance_db
}  // namespace cuttlefish
