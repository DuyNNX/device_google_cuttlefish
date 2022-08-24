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

#include "host/commands/cvd/instance_record.h"

#include <android-base/logging.h>

#include "host/commands/cvd/instance_group_record.h"

namespace cuttlefish {
namespace instance_db {

LocalInstance::LocalInstance(const int instance_id, LocalInstanceGroup* parent)
    : internal_name_(std::to_string(instance_id)), parent_(parent) {
  CHECK(parent_) << "parent for a local instance must not be nullptr";
  fields_["instance-id"] = std::to_string(instance_id);
}

int LocalInstance::InstanceId() const {
  const auto itr = fields_.find("instance_id");
  CHECK(itr != fields_.end()) << "instance-id must exist";
  return std::stoi(itr->second);
}

std::string LocalInstance::InternalDeviceName() const {
  return parent_->InternalGroupName() + "-" + internal_name_;
}

std::string LocalInstance::InternalName() const { return internal_name_; }

const LocalInstanceGroup* LocalInstance::Parent() const { return parent_; }

}  // namespace instance_db
}  // namespace cuttlefish
