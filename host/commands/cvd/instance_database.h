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
#include <vector>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/instance_group_record.h"
#include "host/commands/cvd/instance_record.h"

namespace cuttlefish {
namespace instance_db {

template <typename InstanceDatabase>
struct TypeDefinition {
  using Value = std::string;
  using Query = std::pair<std::string, Value>;
  using Queries = std::vector<Query>;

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

  Result<std::string> GetCuttlefishConfigPath(const std::string& home) const;

  // returns CF_ERR if the home_directory is already taken
  Result<void> AddInstanceGroup(const std::string& home_dir,
                                const std::string& host_binaries_dir);

  /** Finds an InstanceGroupRecord, and add new InstanceRecord to it
   *
   * returns CF_ERR if group does not exist in this database
   *
   * Note that "group" is just a key.
   * addressof(found_group) != addressof(group)
   *
   */
  Result<void> AddInstance(const LocalInstanceGroup& group, const int id);

  /*
   *  auto group = CF_EXPEC(FindGroups(...));
   *  RemoveInstanceGroup(group)
   */
  bool RemoveInstanceGroup(const LocalInstanceGroup& group);
  const auto& InstanceGroups() const { return local_instance_groups_; }
  void Clear();

  Result<Set<LocalInstanceGroup>> FindGroups(const Queries& queries);
  Result<Set<LocalInstanceGroup>> FindGroups(const Queries& queries) const;
  Result<Set<LocalInstance>> FindInstances(const Queries& queries);
  Result<Set<LocalInstance>> FindInstances(const Queries& queries) const;

  Result<Set<LocalInstanceGroup>> FindGroups(const Query& query);
  Result<Set<LocalInstanceGroup>> FindGroups(const Query& query) const;
  Result<Set<LocalInstance>> FindInstances(const Query& query);
  Result<Set<LocalInstance>> FindInstances(const Query& query) const;

  /*
   * FindGroup/Instance method must be used when exactly one instance/group
   * is expected to match the query
   */
  Result<LocalInstanceGroup> FindGroup(const Queries& queries);
  Result<LocalInstanceGroup> FindGroup(const Queries& queries) const;
  Result<LocalInstance> FindInstance(const Queries& queries);
  Result<LocalInstance> FindInstance(const Queries& queries) const;

  Result<LocalInstanceGroup> FindGroup(const Query& query);
  Result<LocalInstanceGroup> FindGroup(const Query& query) const;
  Result<LocalInstance> FindInstance(const Query& query);
  Result<LocalInstance> FindInstance(const Query& query) const;

 private:
  using Handlers = std::tuple<Map<std::string, GroupHandler>,
                              Map<std::string, InstanceHandler>,
                              Map<std::string, ConstGroupHandler>,
                              Map<std::string, ConstInstanceHandler>>;

  template <typename T>
  Result<Set<T>> Find(const Query& query);

  template <typename T>
  Result<Set<T>> Find(const Query& query) const;

  template <typename T>
  Result<Set<T>> Find(const Queries& queries);

  template <typename T>
  Result<Set<T>> Find(const Queries& queries) const;

  template <typename T>
  Result<T> FindOne(const Query& query);

  template <typename T>
  Result<T> FindOne(const Query& query) const;

  template <typename T>
  Result<T> FindOne(const Queries& queries);

  template <typename T>
  Result<T> FindOne(const Queries& queries) const;

  template <typename T, typename F>
  void Register(const std::string& key, F&& member_function);

  template <typename T, typename F, typename... Args>
  void Register(const std::string& key, F&& member_function, Args&&... args);

  template <typename T, typename F>
  void RegisterConst(const std::string& key, F&& member_function);

  template <typename T, typename F, typename... Args>
  void RegisterConst(const std::string& key, F&& member_function,
                     Args&&... args);

  template <typename T>
  auto& GetHandlerMap();

  template <typename T>
  const auto& GetHandlerMap() const;

  // actual Find implementations
  Result<Set<LocalInstanceGroup>> FindGroupsByHome(const Value& home);
  Result<Set<LocalInstanceGroup>> FindGroupsByHomeConst(
      const Value& home) const;
  Result<Set<LocalInstance>> FindInstancesById(const Value& id);
  Result<Set<LocalInstance>> FindInstancesByIdConst(const Value& id) const;

  std::vector<LocalInstanceGroup> local_instance_groups_;
  Handlers handlers_;
};

}  // namespace instance_db
}  // namespace cuttlefish
