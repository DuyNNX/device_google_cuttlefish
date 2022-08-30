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
#include <string>
#include <unordered_map>
#include <unordered_set>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/instance_record.h"

namespace cuttlefish {
namespace instance_db {

class LocalInstanceGroup;
class LocalInstanceGroupImpl {
  friend class LocalInstanceGroup;

 public:
  LocalInstanceGroupImpl() = default;
  LocalInstanceGroupImpl(const std::string& home_dir,
                         const std::string& host_binaries_dir);
  LocalInstanceGroupImpl(LocalInstanceGroupImpl&&) = default;
  LocalInstanceGroupImpl(const LocalInstanceGroupImpl&) = default;
  LocalInstanceGroupImpl& operator=(LocalInstanceGroupImpl&&) = default;
  LocalInstanceGroupImpl& operator=(const LocalInstanceGroupImpl&) = default;
  // TODO(stephenkim): Replace with default operator== in C++20
  bool operator==(const LocalInstanceGroupImpl& target) const {
    return Compare(target);
  }

  const std::string& InternalGroupName() const { return internal_group_name_; }
  const std::string& HomeDir() const { return home_dir_; }
  const std::string& HostBinariesDir() const { return host_binaries_dir_; }
  Result<std::string> GetCuttlefishConfigPath() const;

 private:
  bool Compare(const LocalInstanceGroupImpl& target) const {
    // list all fields
    return (home_dir_ == target.home_dir_) &&
           (host_binaries_dir_ == target.host_binaries_dir_) &&
           (internal_group_name_ == target.internal_group_name_);
  }
  std::size_t HashCode() const noexcept;
  std::string home_dir_;
  std::string host_binaries_dir_;

  // for now, "cvd", which is "cvd-".remove_suffix(1)
  std::string internal_group_name_;
};

/**
 * TODO(kwstephenkim): add more methods, fields, and abstract out Instance
 *
 * Needs design changes to support both Remote Instances
 */
class LocalInstanceGroup {
 public:
  LocalInstanceGroup(const std::string& home_dir,
                     const std::string& host_binaries_dir);
  /*
   * default copy or move does not update the parent_ of LocalInstance
   * That should be done manually.
   */
  LocalInstanceGroup(LocalInstanceGroup&&);
  LocalInstanceGroup(const LocalInstanceGroup&);
  LocalInstanceGroup& operator=(LocalInstanceGroup&&);
  LocalInstanceGroup& operator=(const LocalInstanceGroup&);

  const std::string& InternalGroupName() const {
    return impl_.InternalGroupName();
  }
  const std::string& HomeDir() const { return impl_.HomeDir(); }
  const std::string& HostBinariesDir() const { return impl_.HostBinariesDir(); }
  Result<std::string> GetCuttlefishConfigPath() const {
    return impl_.GetCuttlefishConfigPath();
  }

  const std::unordered_set<LocalInstance> Instances() const {
    return instances_;
  }
  /**
   * return error if instance id of instance is taken AND that taken id
   * belongs to this group
   */
  Result<void> AddInstance(const int instance_id);
  Result<void> AddInstance(const LocalInstance& instance);
  bool HasInstance(const int instance_id) const;
  std::size_t HashCode() const noexcept;

 private:
  /**
   * Set *this as the parent of all instances in this->instances_
   *
   * used only after copy/move from other LocalInstanceGroup
   */
  void SetParent();
  LocalInstanceGroupImpl impl_;
  std::unordered_set<LocalInstance> instances_;
};

}  // namespace instance_db
}  // namespace cuttlefish

template <>
struct std::hash<cuttlefish::instance_db::LocalInstanceGroup> {
  using LocalInstanceGroup = cuttlefish::instance_db::LocalInstanceGroup;
  std::size_t operator()(const LocalInstanceGroup& group) const noexcept {
    return group.HashCode();
  }
};
