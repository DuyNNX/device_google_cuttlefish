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
#include <utility>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/instance_group_record.h"
#include "host/commands/cvd/instance_record.h"

namespace cuttlefish {
namespace instance_db {

template <typename InstanceDatabase>
struct TypeDefinition {
  using Value = std::string;
  using Query = std::pair<std::string, Value>;

  template <typename T>
  using Set = std::unordered_set<T>;

  template <typename K, typename V>
  using Map = std::unordered_map<K, V>;

  template <typename T>
  using Handler = std::function<Result<Set<T>>(const Value&)>;

  template <typename T>
  using ConstHandler =
      std::function<Result<Set<T>>(const InstanceDatabase*, const Value&)>;

  using GroupHandler = Handler<LocalInstanceGroup>;
  using InstanceHandler = Handler<LocalInstance>;
  using ConstGroupHandler = ConstHandler<LocalInstanceGroup>;
  using ConstInstanceHandler = ConstHandler<LocalInstance>;
};

// TODO(kwstephenkim): make this per-user instance database
class InstanceDatabase : public TypeDefinition<InstanceDatabase> {
 public:
  InstanceDatabase();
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
  Result<Set<LocalInstanceGroup>> FindGroupsByHome(const Value& home);
  //  Result<Set<LocalInstanceGroup>> FindGroupsByHome(const Value& home) const;
  Result<Set<LocalInstance>> FindInstancesById(const Value& id);
  Result<Set<LocalInstance>> FindInstancesById(const Value& id) const;

  template <typename T>
  Result<Set<T>> Find(const Query& query);

  template <typename T>
  Result<Set<T>> Find(const Query& query) const;

  template <typename T>
  auto& GetHandlerMap();

  template <typename T>
  const auto& GetHandlerMap() const;

  using raw_group_handler_t =
      Result<Set<LocalInstanceGroup>> InstanceHandler::*(const Value&);

  Handler<LocalInstanceGroup> GetHandler(raw_group_handler_t& func) {
    Handler<LocalInstanceGroup> handler =
        [this, &func](const Value& v) -> Result<Set<LocalInstanceGroup>> {
      return (this->*func)(v);
    };
    return handler;
  }

  std::unordered_set<LocalInstanceGroup> local_instance_groups_;
  Handlers handlers_;
};

}  // namespace instance_db
}  // namespace cuttlefish
