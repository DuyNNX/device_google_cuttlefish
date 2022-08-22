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

#include <functional>
#include <memory>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include "common/libs/utils/result.h"

namespace cuttlefish {
namespace instance_db {

/**
 * TODO(kwstephenkim): add more methods, fields, and abstract out Instance
 *
 * Needs design changes to support both Remote and Local Instances
 */
class LocalInstanceGroup;
class LocalInstance {
  friend class LocalInstanceGroup;

 public:
  /* names:
   *
   *  As of 08/21/2022, the name of a cuttlefish instance is cvd-N. For now,
   * instance groups share the "cvd-" prefix. So, "cvd" is the group name, and
   * "N" is the instance specific name. "cvd-N" is the device name.
   *
   * There will be another name the user specify for each instance. However,
   * many components in Cuttlefish traditionally expect the name to be "cvd-N,"
   * and rely on "N" to avoid conflicts in the global resource uses.
   *
   * Thus, we will eventually maintain the internal device name for those
   * existing cuttlefish implementation, and the user-given name.
   *
   */
  std::string InternalName() const;
  std::string InternalDeviceName() const;

  int InstanceId() const { return instance_id_; }
  const LocalInstanceGroup& Parent() const;

  bool operator==(const LocalInstance& instance) const;

 private:
  LocalInstance(const int instance_id, LocalInstanceGroup& parent);

  /*
   * Note: fix operator==() when fields are added
   */
  const int instance_id_;
  const std::string internal_name_;  ///< for now, it is to_string(instance_id_)
  LocalInstanceGroup& parent_;
};

/**
 * TODO(kwstephenkim): add more methods, fields, and abstract out InstanceGroup
 *
 * Needs design changes to support both Remote and Local InstanceGroups
 */
class LocalInstanceGroup {
  friend class InstanceDatabase;
  friend class LocalInstance;

 public:
  std::string InternalGroupName() const { return internal_group_name_; }
  std::string HomeDir() const { return home_dir_; }
  const std::vector<LocalInstance> Instances() const { return instances_; }

  /**
   * return error if instance id of instance is taken AND that taken id
   * belongs to this group
   */
  Result<void> AddInstance(const int instance_id);
  bool HasInstance(const int instance_id) const;
  Result<std::string> GetCuttlefishConfigPath() const;

  bool operator==(const LocalInstanceGroup& instance_group) const {
    if (!NonRecursiveCompare(instance_group)) return false;
    return instance_group.instances_ == instances_;
  }

 private:
  LocalInstanceGroup(const std::string& home_dir,
                     const std::string& host_binaries_dir);
  bool NonRecursiveCompare(const LocalInstanceGroup& instance_group) const;

  /*
   * Note: fix NonRecursiveCompare() when fields are added
   */
  std::string home_dir_;
  std::string host_binaries_dir_;
  // for now, "cvd", which is "cvd-".remove_suffix(1)
  const std::string internal_group_name_;
  std::vector<LocalInstance> instances_;
};

}  // namespace instance_db
}  // namespace cuttlefish

// override std::hash
template <>
struct std::hash<cuttlefish::instance_db::LocalInstance> {
  using LocalInstance = cuttlefish::instance_db::LocalInstance;
  std::size_t operator()(LocalInstance const& instance) const noexcept {
    return std::hash<int>()(instance.InstanceId());
  }
};

template <>
struct std::hash<cuttlefish::instance_db::LocalInstanceGroup> {
  using LocalInstanceGroup = cuttlefish::instance_db::LocalInstanceGroup;
  std::size_t operator()(LocalInstanceGroup const& group) const noexcept {
    return std::hash<std::string>()(group.HomeDir());
  }
};
