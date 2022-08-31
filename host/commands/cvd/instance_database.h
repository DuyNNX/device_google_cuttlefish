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
#include <tuple>
#include <type_traits>
#include <unordered_map>
#include <unordered_set>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/instance_group_record.h"
#include "host/commands/cvd/instance_record.h"

namespace cuttlefish {
namespace instance_db {

template <typename InstanceDatabase>
struct ExportedTypes {
  using Value = std::string;
  using Query = std::pair<std::string, Value>;

  template <typename T>
  using Set = std::unordered_set<T>;

  template <typename K, typename V>
  using Map = std::unordered_map<K, V>;

  template <typename T>
  using Handler = std::function<Set<T>(const Value&)>;

  template <typename T>
  using ConstHandler =
      std::function<Set<T>(const InstanceDatabase*, const Value&)>;
};

// TODO(kwstephenkim): make this per-user instance database
class InstanceDatabase : public ExportedTypes<InstanceDatabase> {
 public:
  using GroupHandler = Handler<LocalInstanceGroup>;
  using InstanceHandler = Handler<LocalInstance>;
  using ConstGroupHandler = ConstHandler<LocalInstanceGroup>;
  using ConstInstanceHandler = ConstHandler<LocalInstance>;

  InstanceDatabase() = default;
  bool IsEmpty() const;

  Result<Set<LocalInstanceGroup>> FindGroups(const Query& query);
  Result<Set<LocalInstanceGroup>> FindGroups(const Query& query) const;
  Result<Set<LocalInstance>> FindInstances(const Query& query);
  Result<Set<LocalInstance>> FindInstances(const Query& query) const;

 private:
  using Handlers = std::tuple<Map<std::string, GroupHandler>,
                              Map<std::string, InstanceHandler>,
                              Map<std::string, ConstGroupHandler>,
                              Map<std::string, ConstInstanceHandler>>;

  Set<LocalInstanceGroup> FindGroupsByHome(const std::string& home);
  Set<LocalInstance> FindInstancesById(const std::string& id);

  template <typename T>
  Result<Set<T>> Find(const Query& query);

  template <typename T>
  Result<Set<T>> Find(const Query& query) const;

  template <typename T>
  auto GetHandlerMap();

  template <typename T>
  const auto& GetHandlerMap() const;

  std::unordered_set<LocalInstanceGroup> local_instance_groups_;
  Handlers handlers_;
};

template <typename T>
auto InstanceDatabase::GetHandlerMap() {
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

}  // namespace instance_db
}  // namespace cuttlefish
