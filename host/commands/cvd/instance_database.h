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
#include <unordered_map>

#include "host/commands/cvd/instance_per_user_database.h"
#include "host/commands/cvd/instance_record.h"

#include "common/libs/utils/result.h"

namespace cuttlefish {
namespace instance_db {

class InstanceDatabase {
 public:
  using UidType = std::uint64_t;
  InstanceDatabase() = default;

  /**
   * find per-user database, and forward query to it
   *
   */

 private:
  PerUserInstanceDatabasePtr GetPerUserDatabase(const UidType uid);
  std::unordered_map<UidType, PerUserInstanceDatabasePtr> per_user_databases_;
};

}  // namespace instance_db
}  // namespace cuttlefish
