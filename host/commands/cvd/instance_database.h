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
#include <unordered_map>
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

 private:
  PerUserInstanceDatabase() = default;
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
