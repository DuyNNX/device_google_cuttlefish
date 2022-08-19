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

#include <cstdint>
#include <memory>
#include <optional>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "host/commands/cvd/instance_record.h"

namespace cuttlefish {
namespace instance_db {

using PerUserInstanceDatabasePtr = std::shared_ptr<PerUserInstanceDatabase>;

class PerUserInstanceDatabase {
 public:
  static PerUserInstanceDatabasePtr Create();
  /**
   * adding groups and/or instances
   */

  /**
   * search Instance Group/instances
   *
   */
  template <typename... Pairs>
  std::optional<std::unordered_set<InstanceRecordPtr>> Search(
      const std::pair<std::string, std::string>& query, Pairs&&... args) {
    auto result0 = Search(query);
    auto result1 = Search(std::forward<Pairs>(args)...);
    return Intersection(result0, result1);
  }

  std::optional<std::unordered_set<InstanceRecordPtr>> Search(
      const std::pair<std::string, std::string>& query) {
    using MemFunc = std::unordered_set<InstanceRecordPtr> (
        PerUserInstanceDatabase::*)(const std::string& val);
    const auto& [key, value] = query;
    static std::unordered_set<std::string, MemFunc> query_handlers = {
        // add key -> method mapping like..
        // std::make_pair("foo", &X::Foo)
    };
    if (query_handlers.find(key) == query_handlers.end()) {
      return nullopt;
    }
    return (this->*query_handlers[key])(value);
  }

 private:
  PerUserInstanceDatabase() = default;

  template <typename T>
  std::unordered_set<T> Intersection(const std::unordered_set<T>& s1,
                                     const std::unordered_set<T>& s2) {
    std::unordered_set<T> result;
    for (const auto& e : s2) {
      if (s1.find(e) != s1.end()) {
        result.emplace_back(e);
      }
    }
    return result;
  }

  /**
   * add individual search method
   */

  std::vector<InstanceGroupRecordPtr> instance_groups_;
};

class InstanceDatabase {
 public:
  using UidType = std::uint64_t;
  InstanceDatabase() = default;
  PerUserInstanceDatabasePtr GetPerUserDatabase(const UidType uid);

 private:
  std::unordered_map<UidType, PerUserInstanceDatabasePtr> per_user_databases_;
};

}  // namespace instance_db
}  // namespace cuttlefish
