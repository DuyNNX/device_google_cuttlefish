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

InstanceDatabase::InstanceDatabase() {
  // std::function  := member function
  Handler<LocalInstanceGroup> handler =
      [this](const Value& v) -> Result<Set<LocalInstanceGroup>> {
    return FindGroupsByHome(v);
  };
}

bool InstanceDatabase::IsEmpty() const {
  return local_instance_groups_.empty();
}

template <typename T>
auto& InstanceDatabase::GetHandlerMap() {
  return std::get<Map<std::string, Handler<T>>>(handlers_);
}

template <typename T>
const auto& InstanceDatabase::GetHandlerMap() const {
  return std::get<Map<std::string, ConstHandler<T>>>(handlers_);
}

template <typename T>
Result<InstanceDatabase::Set<T>> InstanceDatabase::Find(const Query& query) {
  static_assert(std::is_same<T, LocalInstance>::value ||
                std::is_same<T, LocalInstanceGroup>::value);
  auto&& handlers = GetHandlerMap<T>();
  const auto& [key, value] = query;
  auto itr = handlers.find(key);
  if (itr == handlers.end()) {
    return CF_ERR("Handler does not exist for query " << key);
  }
  return (itr->second)(value);
}

template <typename T>
Result<InstanceDatabase::Set<T>> InstanceDatabase::Find(
    const Query& query) const {
  static_assert(std::is_same<T, LocalInstance>::value ||
                std::is_same<T, LocalInstanceGroup>::value);
  auto&& handlers = GetHandlerMap<T>();
  const auto& [key, value] = query;
  auto itr = handlers.find(key);
  if (itr == handlers.end()) {
    return CF_ERR("Handler does not exist for query " << key);
  }
  return (itr->second)(this, value);
}

Result<InstanceDatabase::Set<LocalInstanceGroup>> InstanceDatabase::FindGroups(
    const Query& query) {
  return Find<LocalInstanceGroup>(query);
}

Result<InstanceDatabase::Set<LocalInstanceGroup>> InstanceDatabase::FindGroups(
    const Query& query) const {
  return Find<LocalInstanceGroup>(query);
}

Result<InstanceDatabase::Set<LocalInstance>> InstanceDatabase::FindInstances(
    const Query& query) {
  return Find<LocalInstance>(query);
}

Result<InstanceDatabase::Set<LocalInstance>> InstanceDatabase::FindInstances(
    const Query& query) const {
  return Find<LocalInstance>(query);
}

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

}  // namespace instance_db
}  // namespace cuttlefish
