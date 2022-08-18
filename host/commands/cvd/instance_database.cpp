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

#include <android-base/logging.h>

namespace cuttlefish {
namespace instance_db {
PerUserInstanceDatabasePtr PerUserInstanceDatabase::Create() {
  auto new_per_user_database = new PerUserInstanceDatabase();
  CHECK(new_per_user_database)
      << "operator new failed to create PerUserInstanceDatabase";
  return std::shared_ptr<PerUserInstanceDatabase>(new_per_user_database);
}

PerUserInstanceDatabasePtr InstanceDatabase::GetPerUserDatabase(
    const InstanceDatabase::UidType uid) {
  if (per_user_databases_.find(uid) == per_user_databases_.end()) {
    per_user_databases_[uid] = PerUserInstanceDatabase::Create();
  }
  return per_user_databases_[uid];
}

}  // namespace instance_db
}  // namespace cuttlefish
