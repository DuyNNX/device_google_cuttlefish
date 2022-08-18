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
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "host/commands/cvd/instance_record.h"

#include "common/libs/utils/result.h"

namespace cuttlefish {
namespace instance_db {

class PerUserInstanceDatabase;
using PerUserInstanceDatabasePtr = std::shared_ptr<PerUserInstanceDatabase>;

class PerUserInstanceDatabase {
 public:
  static PerUserInstanceDatabasePtr Create();
  /*
   * adding groups and/or instances
   */

  /*
   * search Instance Group/instances
   *
   */

 private:
  PerUserInstanceDatabase() = default;

  template <typename T>
  static std::unordered_set<T> Intersection(const std::unordered_set<T>& s1,
                                            const std::unordered_set<T>& s2) {
    std::unordered_set<T> result;
    for (const auto& e : s2) {
      if (s1.find(e) != s1.end()) {
        result.insert(e);
      }
    }
    return result;
  }
  /*
    using MemFunc = std::unordered_set<InstanceRecordPtr> (
        PerUserInstanceDatabase::*)(const std::string& val);
    static std::unordered_set<std::string, MemFunc> search_handlers_;
  */

  /**
   * add group search method
   */
  std::unordered_set<InstanceGroupRecordPtr> ByInstanceNumeridId(
      const std::string& id_str) const;
  std::unordered_set<InstanceGroupRecordPtr> ByGroupName(
      const std::string& group_name) const;
  std::unordered_set<InstanceGroupRecordPtr> ByHomeEnv(
      const std::string& home) const;

  std::vector<InstanceGroupRecordPtr> instance_groups_;
};

}  // namespace instance_db
}  // namespace cuttlefish
