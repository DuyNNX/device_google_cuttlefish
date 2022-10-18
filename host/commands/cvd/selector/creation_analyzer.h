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

#include <sys/socket.h>  // for ucred

#include <memory>
#include <optional>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "common/libs/utils/result.h"

#include "host/commands/cvd/instance_lock.h"
#include "host/commands/cvd/selector/instance_database.h"
#include "host/commands/cvd/selector/selector_cmdline_parser.h"

namespace cuttlefish {
namespace selector {

struct InstanceReport {
  InstanceReport() = default;
  InstanceReport(const unsigned id, const std::string& per_instance_name,
                 InstanceLockFile&& instance_file_lock)
      : instance_id_(id),
        per_instance_name_(per_instance_name),
        instance_lock_file_(std::move(instance_lock_file)) {}

  const unsigned instance_id_;
  const std::string per_instance_name_;
  InstanceLockFile instance_file_lock_;
};

/**
 * Creation is currently group by group
 *
 * If you want one instance, you should create a group with one instance.
 */
struct SelectorGroupCreationReport {
  std::string home;
  std::string host_artifacts_path;  ///< e.g. out/host/linux-x86
  std::string group_name;
  std::vector<InstanceReport> instances;
  std::vector<std::string> args;
  std::unordered_map<std::string, std::string> envs;
};

/**
 * Instance IDs:
 *  Use the InstanceNumCalculator's logic
 *
 * HOME directory:
 *  If given in envs and is different from the system-wide home, use it
 *  If not, try $(SYSTEM_WIDE_HOME)/.cuttlefish_home/group_name
 *
 * host_artifacts_path:
 *  ANDROID_HOST_OUT must be given.
 *
 * Group name:
 *  if --name is given and a group name, use it
 *  if --name is given and an instance name, use its group name
 *    e.g. --name=cool-group-foo --> cool-group is the group name.
 *  if --name is not given, use the default name, "cvd"
 *
 * Per-instance name:
 *  if --name is given and a group name, use instance id
 *  if --name is given and an instance name, take its per-instance name
 *    e.g. --name=cool-group-foo --> foo is the per-instance name.
 *  if --name is not given, use the default name, which is the instance id
 *
 * Number of instances:
 *  if none of --num_instances and --instance_nums is given, 1
 *  if --instance_nums is given,
 *     --base_instance_num banned,
 *     --num_instances must match
 *  if --instance_nums is not given and --num_instances is given, use it
 *  Or, 1
 *
 *  If --instance_nums is given and has multiple items,
 *   CUTTLEFISH_INSTANCE must be removed
 *
 *  If # of instances is 1,
 *   CUTTLEFISH_INSTANCE must be re-set with instance id
 *
 *  If # of instances > 1 but --instances_nums is not given, the first instance
 *  id must be set to CUTTLEFISH_INSTANCE
 *    --base_instance_num exists --> use it
 *    If none of them exists but CUTTLEFISH_INSTANCE exists: keep it
 *
 * p.s.
 *  dependency: (a-->b means b depends on a)
 *    group_name --> HOME
 *    instance ids --> per_instance_name
 *
 */
class CreationAnalyzer {
 public:
  CreationAnalyzer(const std::vector<std::string>& cmd_args,
                   const std::unordered_map<std::string, std::string>& envs,
                   const std::vector<std::string>& selector_args,
                   const std::optional<ucred>& ucred,
                   InstanceLockFileManager& instance_lock_file_manager);
  Result<SelectorGroupCreationReport> Analyze();

 private:
  using IdAllocator = UniqueResourceAllocator<unsigned>;

  /**
   * calculate n_instances_ and instance_ids_
   */
  Result<std::vector<InstanceReport>> AnalyzeInstanceIdsWithLock();
  Result<std::string> AnalyzeGroupName();
  /**
   * Figures out the HOME directory
   *
   *  If given in envs and is different from the system-wide home, use it
   *  If not, try $(SYSTEM_WIDE_HOME)/.cuttlefish_home/group_name
   *
   * The issue here is, mostly, HOME is given anyway. How would we tell
   * if the HOME is given explicitly or not?
   * e.g. HOME=/any/path cvd start vs. cvd start
   *
   */
  Result<std::string> AnalyzeHome();

  Result<std::vector<InstanceLockFile>> AnalyzeInstanceIdsWithLockInternal();

  // inputs
  std::vector<std::string> args_;
  std::unordered_map<std::string, std::string> envs_;
  std::vector<std::string> selector_args_;
  const std::optional<ucred> ucred_;

  // information to return later
  std::string home_;
  std::optional<std::string> host_artifacts_path_;  ///< e.g. out/host/linux-x86
  std::optional<std::string> group_name_;
  std::optional<std::vector<std::string>> per_instance_names_;

  // internal, temporary
  SelectorFlagsParser selector_options_parser_;
  InstanceLockFileManager& instance_lock_file_manager_;
  InstanceDatabase& instance_db_;
  /**
   * all_args are parsed, and separated into cmd_args and selector args
   */
  bool selector_args_separated_;
};

}  // namespace selector
}  // namespace cuttlefish
