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

#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace instance_db {
namespace {

std::string InternalInstanceName(const int id) { return std::to_string(id); }

std::string InternalGroupName() {
  std::string_view sv{kCvdNamePrefix};
  // assuming kCvdNamePrefix == "cvd-"
  // but.. CHECK(kCvdNamePrefix == "cvd-") might be too much
  if (sv != "cvd-") {
    LOG(ERROR) << "kCvdNamePrefix is expected to be "
               << "cvd-";
  }
  sv.remove_suffix(1);
  return std::string{sv};
}

}  // namespace

InstanceRecord::InstanceRecord(InstanceGroupRecordPtr parent,
                               const InstanceRecordConfig& info)
    : per_instance_name_(info.per_instance_name_),
      instance_numeric_id_(info.instance_numeric_id_),
      internal_name_(InternalInstanceName(instance_numeric_id_)),
      build_target_(info.build_target_),
      cmdline_args_map_(info.cmdline_args_),
      env_map_(info.envs_),
      parent_(parent) {
  CHECK(parent_) << "Parent InstanceGroupRecord for InstanceRecord must not be "
                 << "nullptr";
}

std::optional<std::string> InstanceRecord::HostBuildId() const {
  return parent_->HostBuildId();
}

std::string InstanceRecord::HomeDir() const { return parent_->HomeDir(); }

std::string InstanceRecord::HostBinariesDir() const {
  return parent_->HostBinariesDir();
}

void InstanceRecord::CheckParent() {
  CHECK(parent_) << "parent_ must not be null in InstanceRecord";
}

InstanceGroupRecord::InstanceGroupRecord(
    const std::string& group_name, const std::string& home_dir,
    const std::string& host_binaries_dir,
    const std::optional<std::string>& host_build_id)
    : group_name_(group_name),
      internal_name_{InternalGroupName()},
      home_dir_(home_dir),
      host_binaries_dir_(host_binaries_dir),
      host_build_id_(host_build_id) {}

InstanceGroupRecordPtr InstanceGroupRecord::CreateInstanceGroupRecord(
    const std::string& group_name, const std::string& home_dir,
    const std::string& host_binaries_dir,
    std::optional<std::string> host_build_id) {
  InstanceGroupRecord* new_group = new InstanceGroupRecord(
      group_name, home_dir, host_binaries_dir, host_build_id);
  CHECK(new_group) << "operator new failed to create InstanceGroupRecord";
  return std::shared_ptr<InstanceGroupRecord>(new_group);
}

void InstanceGroupRecord::AddInstance(const InstanceRecord& instance_record) {
  instances_.emplace_back(instance_record);
}

}  // namespace instance_db
}  // namespace cuttlefish
