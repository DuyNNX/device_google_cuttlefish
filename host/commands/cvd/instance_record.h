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
#include <string_view>
#include <vector>

#include "instance_record_config.h"

namespace cuttlefish {
namespace instance_db {

class InstanceGroupRecord;
using InstanceGroupRecordPtr = std::shared_ptr<InstanceGroupRecord>;

class InstanceRecord {
  friend class InstanceGroupRecord;

 public:
  std::string PerInstanceName() const { return per_instance_name_; }
  int InstanceNumericId() const { return instance_numeric_id_; }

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
  // parent is only set in the constructor, and guaranteed to be non-null
  std::optional<std::string> HostBuildId() const;
  std::string HomeDir() const;
  std::string HostBinariesDir() const;

 private:
  InstanceRecord(InstanceGroupRecordPtr parent,
                 const InstanceRecordConfig& info);

  void CheckParent();
  std::string per_instance_name_;

  /**
   * traditionally, --num_instances=N. Each instance took a unique id from
   * 0 through N-1. This is that unique number in [0, N-1].
   */
  int instance_numeric_id_;

  // to_string(numeric_id_), to use kCvdNamePrefix + instance_numeric_id_
  // as a internal name of each device
  std::string internal_name_;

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
};

using InstanceRecordPtr = std::shared_ptr<InstanceRecord>;

class InstanceGroupRecord {
 public:
  static InstanceGroupRecordPtr CreateInstanceGroupRecord(
      const std::string& group_name, const std::string& home_dir,
      const std::string& host_binaries_dir,
      std::optional<std::string> host_build_id);

  void AddInstance(const InstanceRecord& instance_record);
  std::optional<std::string> HostBuildId() const { return host_build_id_; }
  std::string HomeDir() const { return home_dir_; }
  std::string HostBinariesDir() const { return host_binaries_dir_; }
  std::string GroupName() const { return group_name_; }
  std::string InternalName() const { return internal_name_; }
  std::optional<InstanceRecord> InstanceByNumericId(const int id) const {
    for (const auto& instance_record : instances_) {
      if (instance_record.InstanceNumericId() == id) {
        return {instance_record};
      }
    }
    return std::nullopt;
  }

 private:
  InstanceGroupRecord(const std::string& group_name,
                      const std::string& home_dir,
                      const std::string& host_binaries_dir,
                      const std::optional<std::string>& host_build_id);

  std::string group_name_;
  std::string internal_name_;  // kCvdNamePrefix
  std::string home_dir_;
  std::string host_binaries_dir_;
  std::optional<std::string> host_build_id_;

  std::vector<InstanceRecord> instances_;
};

}  // namespace instance_db
}  // namespace cuttlefish
