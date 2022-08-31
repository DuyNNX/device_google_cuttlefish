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

template <typename T, typename F>
InstanceDatabase& InstanceDatabase::Register(const std::string& key,
                                             F&& member_function) {
  auto functor = std::bind(member_function, this, std::placeholders::_1);
  auto& handler_map = std::get<Map<std::string, Handler<T>>>(handlers_);
  handler_map[key] = functor;
  return *this;
}

template <typename T, typename F>
InstanceDatabase& InstanceDatabase::RegisterConst(const std::string& key,
                                                  F&& member_function) {
  auto functor =
      std::bind(member_function, std::placeholders::_1, std::placeholders::_2);
  auto& handler_map = std::get<Map<std::string, ConstHandler<T>>>(handlers_);
  handler_map[key] = functor;
  return *this;
}

InstanceDatabase::InstanceDatabase() {
  Register<LocalInstanceGroup>("home", &InstanceDatabase::FindGroupsByHome);
  RegisterConst<LocalInstanceGroup>("home",
                                    &InstanceDatabase::FindGroupsByHomeConst);
  Register<LocalInstance>("instance-id", &InstanceDatabase::FindInstancesById);
  RegisterConst<LocalInstance>("instance-id",
                               &InstanceDatabase::FindInstancesByIdConst);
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

}  // namespace instance_db
}  // namespace cuttlefish
