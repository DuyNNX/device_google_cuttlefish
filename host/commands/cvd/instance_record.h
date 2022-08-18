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

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>

#include <android-base/logging.h>
#include <android-base/result.h>

#include "common/libs/utils/result.h"

namespace cuttlefish {

struct InstanceRecordConfig {
  std::string per_instance_name_;
  int instance_numeric_id_;
  std::string home_dir_;
  std::string host_binaries_dir_;
  std::unordered_set<std::string> build_target_;
  std::unordered_map<std::string, std::string> envs_;
  std::unordered_map<std::string, std::string> cmdline_args_;
  std::optional<std::string> system_build_id_;
  std::optional<std::string> vender_build_id_;
  std::optional<std::string> kernel_build_id_;
  std::optional<std::string> bootloader_build_id_;
};

class InstanceGroupRecord;
using InstanceGroupRecordPtr = std::shared_ptr<InstanceGroupRecord>;

class InstanceRecord {
  friend class InstanceGroupRecord;

 public:
  std::string PerInstanceName() const { return per_instance_name_; }
  int InstanceNumbericId() const { return instance_numeric_id_; }

  auto HomeDir() const { return home_dir_; }
  auto EnvironmentVariables() const { return env_map_; }
  auto CommandlineArguments() const { return cmdline_args_map_; }

  std::unordered_set<std::string> BuildTargets() const { return build_target_; }
  std::optional<std::string> BootloaderBuildId() const {
    return bootloader_build_id_;
  }
  std::optional<std::string> KernelBuildId() const { return kernel_build_id_; }
  std::optional<std::string> SystemBuildId() const { return system_build_id_; }
  std::optional<std::string> VendorBuildId() const { return vender_build_id_; }

  // from parent
  std::optional<std::string> HostBuildId() const;

 private:
  InstanceRecord(InstanceGroupRecordPtr parent,
                 const InstanceRecordConfig& info);
  std::string per_instance_name_;
  /**
   * traditionally, --num_instances=N. Each instance took a unique id from
   * 0 through N-1. This is that unique number in [0, N-1].
   */
  int instance_numeric_id_;

  /**
   * as userdebug targets may appear as a different non-userdebug
   * target, we keep all of them
   */
  std::unordered_set<std::string> build_target_;
  std::optional<std::string> bootloader_build_id_;
  std::optional<std::string> kernel_build_id_;
  std::optional<std::string> system_build_id_;
  std::optional<std::string> vender_build_id_;

  std::unordered_map<std::string, std::string> cmdline_args_map_;
  std::unordered_map<std::string, std::string> env_map_;
  /**
   * traditionally, stored in HOME
   */
  std::string home_dir_;
  /**
   * traditionally, related to ANDROID_HOST_OUT
   */
  std::string host_binaries_dir_;
  std::shared_ptr<InstanceGroupRecord> parent_;
};

class InstanceGroupRecord {
 public:
  static InstanceGroupRecordPtr CreateHomogeneousInstanceGroup(
      const int base_instance_num, const int num_instances,
      const std::string& group_name,
      const InstanceRecordConfig& universal_instance_config,
      const std::optional<std::string>& host_build_id);

  static InstanceGroupRecordPtr CreateHomogeneousInstanceGroup(
      const int base_instance_num, const std::string& group_name,
      const InstanceRecordConfig& universal_instance_config,
      const std::optional<std::string>& host_build_id) {
    return CreateHomogeneousInstanceGroup(base_instance_num, 1, group_name,
                                          universal_instance_config,
                                          host_build_id);
  }

  static InstanceGroupRecordPtr CreateInstanceGroupRecord(
      const std::string& group_name, std::optional<std::string> host_build_id);

  void AddInstance(const InstanceRecord& instance_record);
  std::optional<std::string> HostBuildId() const { return host_build_id_; }

 private:
  InstanceGroupRecord(const std::string& group_name,
                      const std::optional<std::string>& host_build_id)
      : group_name_(group_name), host_build_id_(host_build_id) {}

  std::string group_name_;
  std::optional<std::string> host_build_id_;
  std::vector<InstanceRecord> instances_;
};

}  // namespace cuttlefish
