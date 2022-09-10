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

#include "host/commands/cvd/instance_database_utils.h"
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
      cuttlefish::selector::kHomeField,
      [this](const Value& home) -> Result<Set<LocalInstanceGroup>> {
        return FindGroupsByHome(home);
      },
      group_handlers_);
  Register<LocalInstanceGroup>(
      cuttlefish::selector::kGroupNameField,
      [this](const Value& group_name) -> Result<Set<LocalInstanceGroup>> {
        return FindGroupsByName(group_name);
      },
      group_handlers_);
  Register<LocalInstance>(
      cuttlefish::selector::kInstanceIdField,
      [this](const Value& id) -> Result<Set<LocalInstance>> {
        return FindInstancesById(id);
      },
      instance_handlers_);

  Register<LocalInstance>(
      cuttlefish::selector::kNameField,
      // e.g. "cvd-1"
      [this](const Value& name) -> Result<Set<LocalInstance>> {
        return FindInstancesByName(name);
      },
      instance_handlers_);
}

bool InstanceDatabase::IsEmpty() const {
  return local_instance_groups_.empty();
}

template <typename T>
Result<InstanceDatabase::Set<T>> InstanceDatabase::Find(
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

template <typename T>
Result<InstanceDatabase::Set<T>> InstanceDatabase::Find(
    const Queries& queries,
    const Map<FieldName, ConstHandler<T>>& handler_map) const {
  static_assert(std::is_same<T, LocalInstance>::value ||
                std::is_same<T, LocalInstanceGroup>::value);
  if (queries.empty()) {
    return CF_ERR("Queries must not be empty");
  }
  auto first_set = CF_EXPECT(Find<T>(queries[0], handler_map));
  for (int i = 1; i < queries.size(); i++) {
    auto subset = CF_EXPECT(Find<T>(queries[i], handler_map));
    first_set = Intersection(first_set, subset);
  }
  return {first_set};
}

template <typename T>
Result<T> InstanceDatabase::FindOne(
    const Query& query,
    const Map<FieldName, ConstHandler<T>>& handler_map) const {
  auto set = CF_EXPECT(Find<T>(query, handler_map));
  if (set.size() != 1) {
    return CF_ERR("Only one Instance (Group) is expected but "
                  << set.size() << " was found.");
  }
  return {*set.cbegin()};
}

template <typename T>
Result<T> InstanceDatabase::FindOne(
    const Queries& queries,
    const Map<FieldName, ConstHandler<T>>& handler_map) const {
  auto set = CF_EXPECT(Find<T>(queries, handler_map));
  if (set.size() != 1) {
    return CF_ERR("Only one Instance (Group) is expected but "
                  << set.size() << " was found.");
  }
  return {*set.cbegin()};
}

Result<InstanceDatabase::Set<LocalInstanceGroup>> InstanceDatabase::FindGroups(
    const Query& query) const {
  return Find<LocalInstanceGroup>(query, group_handlers_);
}

Result<InstanceDatabase::Set<LocalInstanceGroup>> InstanceDatabase::FindGroups(
    const Queries& queries) const {
  return Find<LocalInstanceGroup>(queries, group_handlers_);
}

Result<InstanceDatabase::Set<LocalInstance>> InstanceDatabase::FindInstances(
    const Query& query) const {
  return Find<LocalInstance>(query, instance_handlers_);
}

Result<InstanceDatabase::Set<LocalInstance>> InstanceDatabase::FindInstances(
    const Queries& queries) const {
  return Find<LocalInstance>(queries, instance_handlers_);
}

Result<LocalInstanceGroup> InstanceDatabase::FindGroup(
    const Query& query) const {
  return FindOne<LocalInstanceGroup>(query, group_handlers_);
}

Result<LocalInstanceGroup> InstanceDatabase::FindGroup(
    const Queries& queries) const {
  return FindOne<LocalInstanceGroup>(queries, group_handlers_);
}

Result<LocalInstance> InstanceDatabase::FindInstance(const Query& query) const {
  return FindOne<LocalInstance>(query, instance_handlers_);
}

Result<LocalInstance> InstanceDatabase::FindInstance(
    const Queries& queries) const {
  return FindOne<LocalInstance>(queries, instance_handlers_);
}

}  // namespace instance_db
}  // namespace cuttlefish
