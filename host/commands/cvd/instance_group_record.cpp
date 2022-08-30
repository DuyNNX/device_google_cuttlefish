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

#include "host/commands/cvd/instance_group_record.h"

#include <android-base/file.h>
#include <android-base/logging.h>

#include "common/libs/utils/files.h"
#include "host/commands/cvd/instance_database_utils.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace instance_db {

static std::string GenInternalGroupName() {
  std::string_view internal_name{kCvdNamePrefix};  // "cvd-"
  internal_name.remove_suffix(1);                  // "cvd"
  return std::string(internal_name);
}

LocalInstanceGroupImpl::LocalInstanceGroupImpl(
    const std::string& home_dir, const std::string& host_binaries_dir)
    : home_dir_{home_dir},
      host_binaries_dir_{host_binaries_dir},
      internal_group_name_(GenInternalGroupName()) {}

Result<std::string> LocalInstanceGroupImpl::GetCuttlefishConfigPath() const {
  std::string home_realpath;
  if (DirectoryExists(HomeDir())) {
    CHECK(android::base::Realpath(HomeDir(), &home_realpath));
    static const char kSuffix[] = "/cuttlefish_assembly/cuttlefish_config.json";
    std::string config_path = AbsolutePath(home_realpath + kSuffix);
    if (FileExists(config_path)) {
      return config_path;
    }
  }
  return {};
}

std::size_t LocalInstanceGroupImpl::HashCode() const noexcept {
  auto hash_function = std::hash<decltype(home_dir_)>();
  return hash_function(home_dir_);
}

LocalInstanceGroup::LocalInstanceGroup(const std::string& home_dir,
                                       const std::string& host_binaries_dir)
    : impl_(home_dir, host_binaries_dir) {}

void LocalInstanceGroup::SetParent() {
  for (auto& new_instance : instances_) {
    new_instance.parent_ = *this;
  }
}

LocalInstanceGroup::LocalInstanceGroup(LocalInstanceGroup&& src)
    : impl_{std::move(src.impl_)}, instances_{std::move(src.instances_)} {
  SetParent();
}

LocalInstanceGroup::LocalInstanceGroup(const LocalInstanceGroup& src)
    : impl_(src.impl_), instances_(src.instances_) {
  SetParent();
}

LocalInstanceGroup& LocalInstanceGroup::operator=(LocalInstanceGroup&& src) {
  impl_ = std::move(src.impl_);
  instances_ = std::move(src.instances_);
  SetParent();
  return *this;
}

LocalInstanceGroup& LocalInstanceGroup::operator=(
    const LocalInstanceGroup& src) {
  impl_ = src.impl_;
  for (const auto& instance : src.instances_) {
    instances_.emplace_back(instance);
  }
  SetParent();
  return *this;
}

Result<void> LocalInstanceGroup::AddInstance(const int instance_id) {
  if (HasInstance(instance_id)) {
    return CF_ERR("Instance Id " << instance_id << " is taken");
  }
  instances_.emplace_back(instance_id, *this);
  return {};
}

Result<void> LocalInstanceGroup::AddInstance(const LocalInstance& instance) {
  return AddInstance(instance.InstanceId());
}

bool LocalInstanceGroup::HasInstance(const int instance_id) const {
  for (const auto& instance : instances_) {
    if (instance_id == instance.InstanceId()) {
      return true;
    }
  }
  return false;
}

std::size_t LocalInstanceGroup::HashCode() const noexcept {
  return impl_.HashCode();
}

}  // namespace instance_db
}  // namespace cuttlefish
