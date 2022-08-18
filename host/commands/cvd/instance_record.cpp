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

InstanceRecord::InstanceRecord(InstanceGroupRecordPtr parent,
                               const InstanceRecordConfig& info)
    : per_instance_name_(info.per_instance_name_),
      instance_numeric_id_(info.instance_numeric_id_),
      build_target_(info.build_target_),
      cmdline_args_map_(info.cmdline_args_),
      env_map_(info.envs_),
      home_dir_(info.home_dir_),
      host_binaries_dir_(info.host_binaries_dir_),
      parent_(parent) {
  CHECK(parent_) << "Parent InstanceGroupRecord for InstanceRecord must not be "
                 << "nullptr";
}

std::optional<std::string> InstanceRecord::HostBuildId() const {
  return parent_->HostBuildId();
}

InstanceGroupRecordPtr InstanceGroupRecord::CreateHomogeneousInstanceGroup(
    const int base_instance_num, const int num_instances,
    const std::string& group_name,
    const InstanceRecordConfig& universal_instance_config,
    const std::optional<std::string>& host_build_id) {
  auto new_group =
      InstanceGroupRecord::CreateInstanceGroupRecord(group_name, host_build_id);

  InstanceRecordConfig per_instance_config = universal_instance_config;
  for (int i = base_instance_num; i < base_instance_num + num_instances; i++) {
    per_instance_config.instance_numeric_id_ = i;
    InstanceRecord instance_record(new_group, per_instance_config);
    new_group->AddInstance(instance_record);
  }
  return new_group;
}

InstanceGroupRecordPtr InstanceGroupRecord::CreateInstanceGroupRecord(
    const std::string& group_name, std::optional<std::string> host_build_id) {
  InstanceGroupRecord* new_group =
      new InstanceGroupRecord(group_name, host_build_id);
  CHECK(new_group) << "operator new failed to create InstanceGroupRecord";
  return std::shared_ptr<InstanceGroupRecord>(new_group);
}

void InstanceGroupRecord::AddInstance(const InstanceRecord& instance_record) {
  instances_.emplace_back(instance_record);
}

}  // namespace instance_db
}  // namespace cuttlefish
