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

bool InstanceDatabase::IsEmpty() const {
  return local_instance_groups_.empty();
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
