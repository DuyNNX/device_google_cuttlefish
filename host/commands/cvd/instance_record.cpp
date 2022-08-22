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

#include <string_view>

#include <android-base/file.h>
#include <android-base/logging.h>

#include "common/libs/utils/files.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace instance_db {

std::string LocalInstance::InternalDeviceName() const {
  return parent_.InternalGroupName() + "-" + internal_name_;
}

std::string LocalInstance::InternalName() const { return internal_name_; }

const LocalInstanceGroup& LocalInstance::Parent() const { return parent_; }

LocalInstance::LocalInstance(const int instance_id, LocalInstanceGroup& parent)
    : instance_id_(instance_id),
      internal_name_(std::to_string(instance_id_)),
      parent_(parent) {}

/* Potentially, as parent object could be copied around,
 * and the parent has recursively instances as children,
 * there might be not a good way to compare these.
 *
 * Thus, we compare fields that belong to each instance,
 * and run non-recursive compare for the parent
 */
bool LocalInstance::operator==(const LocalInstance& instance) const {
  if (instance_id_ != instance.instance_id_) return false;
  if (internal_name_ != instance.internal_name_) return false;
  // note that parent_ == instance.parent_ will recursively compare
  // their children, so will call this operator==() recursively.
  return parent_.NonRecursiveCompare(instance.parent_);
}

bool LocalInstanceGroup::HasInstance(const int instance_id) const {
  for (const auto& instance : instances_) {
    if (instance_id == instance.InstanceId()) {
      return true;
    }
  }
  return false;
}

bool LocalInstanceGroup::NonRecursiveCompare(
    const LocalInstanceGroup& instance_group) const {
  return (home_dir_ == instance_group.home_dir_) &&
         (host_binaries_dir_ == instance_group.host_binaries_dir_) &&
         (internal_group_name_ == instance_group.internal_group_name_);
}

Result<void> LocalInstanceGroup::AddInstance(const int instance_id) {
  if (HasInstance(instance_id)) {
    return CF_ERR("Instance Id " << instance_id << " is taken");
  }
  LocalInstance new_instance(instance_id, *this);
  instances_.emplace_back(new_instance);
  return {};
}

Result<std::string> LocalInstanceGroup::GetCuttlefishConfigPath() const {
  std::string home_realpath;
  if (DirectoryExists(home_dir_)) {
    CHECK(android::base::Realpath(home_dir_, &home_realpath));
    static const char kSuffix[] = "/cuttlefish_assembly/cuttlefish_config.json";
    std::string config_path = AbsolutePath(home_realpath + kSuffix);
    if (FileExists(config_path)) {
      return config_path;
    }
  }
  return {};
}

static std::string GenInternalGroupName() {
  std::string_view internal_name{kCvdNamePrefix};  // "cvd-"
  internal_name.remove_suffix(1);                  // "cvd"
  return std::string(internal_name);
}

LocalInstanceGroup::LocalInstanceGroup(const std::string& home_dir,
                                       const std::string& host_binaries_dir)
    : home_dir_(home_dir),
      host_binaries_dir_(host_binaries_dir),
      internal_group_name_(GenInternalGroupName()) {}

}  // namespace instance_db
}  // namespace cuttlefish
