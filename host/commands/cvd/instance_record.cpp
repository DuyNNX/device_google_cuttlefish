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

#include "host/command/cvd/instance_record.h"

namespace cuttlefish {

InstanceRecord::InstanceRecord(std::shapred_ptr<InstanceGroupRecord> parent,
                               InstanceRecordConfig&& info)
    : per_instance_name_(info.per_instance_name_),
      instance_offset_(info.instance_offset_),
      build_target_(std::move(info.build_target_)),
      cmdline_args_map_(std::move(info.cmdline_args_)),
      env_map_(std::move(info.envs_)),
      home_dir_(std::move(info.home_dir_)),
      host_binaries_dir_(std::move(info.host_binaries_dir_)),
      parent_(parent) {
  CHECK(parent_) << "Parent InstanceGroupRecord for InstanceRecord must not be "
                 << "nullptr";
  if (!home_dir_ && env_map_.find("HOME") != env_map_.end()) {
    home_dir_ = env_map_["HOME"];
  }
  if (!host_binaries_dir_ && env_map_.find("ANDROID_HOST_OUT")) {
    host_binaries_dir_ = env_map_["ANDROID_HOST_OUT"];
  }
}

std::optional<std::string> InstanceRecord::HostBuildId() const {
  return parent_->HostBuildId();
}

int InstanceRecord::BaseInstanceNum() const {
  return parent_->BaseInstanceNum();
}

static Result<InstanceRecord> InstanceRecord::CreateInstanceRecord(
    std::shapred_ptr<InstanceGroupRecord> parent, InstanceRecordConfig&& info) {
  if (!parent) {
    return CF_ERR("non-null parent must be given");
  }
  return {InstanceRecord(parent, info)};
}

}  // namespace cuttlefish
