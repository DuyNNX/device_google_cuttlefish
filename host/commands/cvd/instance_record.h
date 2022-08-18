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
#include <type_traits>
#include <unordered_map>

#include <android-base/logging.h>
#include <android-base/result.h>

#include "common/libs/utils/result.h"

namespace cuttlefish {

struct InstanceRecordConfig {
  std::string per_instance_name_;
  int instance_offset_;
  std::optional<std::string> home_dir_;
  std::optional<std::string> host_binaries_dir_;
  std::unordered_set<std::string> build_target_;
  std::unordered_map<std::string, std::string> envs_;
  std::unordered_map<std::string, std::string> cmdline_args_;
  std::optional<std::string> system_build_id_;
  std::optional<std::string> vender_build_id_;
  std::optional<std::string> kernel_build_id_;
  std::optional<std::string> bootloader_build_id_;
};

class InstanceGroupRecord;
class InstanceRecord {
  friend class InstanceGroupRecord;

 public:
  static Result<InstanceRecord> CreateInstanceRecord(
      std::shapred_ptr<InstanceGroupRecord> parent,
      InstanceRecordConfig&& info);
  std::string PerInstanceName() const { return per_instance_name_; }
  int InstanceOffset() const { return instance_offeset_; }
  int CalculatedInstanceId() const {
    return BaseInstanceNum() _ + InstanceOffset();
  }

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
  int BaseInstanceNum() const;

 private:
  InstanceRecord(std::shapred_ptr<InstanceGroupRecord> parent,
                 InstanceRecordConfig&& info);
  std::string per_instance_name_;
  /**
   * traditionally, --num_instances=N. Each instance took a unique id from
   * 0 through N-1. This is that unique number in [0, N-1].
   */
  int instance_offeset_;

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
  std::shared_ptr<InstanceGroupRecord> parent_;

  /**
   * traditionally, stored in HOME
   */
  std::string home_dir_;
  /**
   * traditionally, related to ANDROID_HOST_OUT
   */
  std::string host_binaries_dir_;
};

class InstanceGroupRecord {
 public:
  int BaseInstanceNum() const { return base_instance_num_; }

  /**
   * utility functions to create instance groups
   *
   */

  template <typename... Args>
  void AddInstances(const InstanceGroup& first, Args&&... args) {
    AddInstance(first);
    AddInstances(std::forward<Args>(args)...);
  }
  void AddInstances(const std::vector<InstanceGroup>& instance_group) {
    for (const auto& ig : instance_group) {
      AddInstance(ig);
    }
  }
  Result<bool> AddInstance(const InstanceGroup& instance_group) {
    instances_.emplace_back(instances_group);
  }

 private:
  // base instance number in CUTTLEFISH_INSTANCE or --base_instance_num
  /* TODO(kwstephenkim):
   *  note that some branches take both base_instance_num and
   * CUTTLEFISH_INSTANCE. Each branch may differ which to prioritize
   */
  int base_instance_num_;
  std::optional<std::string> host_build_id_;
  std::vector<InstanceRecord> instances_;
};

}  // namespace cuttlefish
