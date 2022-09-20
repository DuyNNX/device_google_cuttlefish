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
#include <vector>

#include "common/libs/utils/result.h"

#include "host/commands/cvd/selector/selector_cvd_flags.h"
#include "host/commands/cvd/unique_integer_allocator.h"

namespace cuttlefish {
namespace selector {

/**
 * Creation is currently group by group
 *
 * If you want one instance, you should create a group with one instance.
 */
struct SelectorGroupCreationReport {
  std::string home;
  std::string host_artifacts_path;  ///< e.g. out/host/linux-x86
  std::string group_name;
  std::unordered_set<int> instance_ids;
  std::vector<std::string> per_instance_names;
  std::vector<std::string> args;
  std::unordered_map<std::string, std::string> envs;
};

/**
 * Instance IDs:
 *  if --instance_nums exist, use them
 *    --base_instance_num is banned.
 *    --num_instances must match if exists
 *  if not and --base_instance_num or CUTTLEFISH_INSTANCE exists:
 *     --base_instance_num has higher precedence
 *     --num_instances decides the set of instance IDs
 *  if --instance_nums, --base_instance_num, and CUTTLEFISH_INSTANCE do not
 *  exist:
 *     Find n free numbers where n is --num_instances.
 *     If no --num_instances, find 1 free number
 *
 * HOME directory:
 *  If given in envs, use it
 *  If not given, try $(SYSTEM_WIDE_HOME)/.cuttlefish_home/group_name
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
  friend class CreationAnalyzerTest;

 public:
  CreationAnalyzer(
      const std::vector<std::string>& cmd_args,
      const std::unordered_map<std::string, std::string>& envs,
      const std::vector<std::string>& selector_args,
      std::unique_ptr<instance_db::UniqueIntegerAllocator>& id_allocator);
  CreationAnalyzer(
      const std::vector<std::string>& all_args,
      const std::unordered_map<std::string, std::string>& envs,
      std::unique_ptr<instance_db::UniqueIntegerAllocator>& id_allocator);
  Result<SelectorGroupCreationReport> Analyze();

 private:
  using IdAllocator = instance_db::UniqueIntegerAllocator;
  Result<void> SeparateCmdAndSelectorArgs();
  /**
   * calculate n_instances_ and instance_ids_
   */
  Result<void> AnalyzeInstanceIds();

  // inputs
  std::vector<std::string> args_;
  std::unordered_map<std::string, std::string> envs_;
  std::vector<std::string> selector_args_;

  // information to return later
  std::optional<std::string> home_;
  std::optional<std::string> host_artifacts_path_;  ///< e.g. out/host/linux-x86
  std::optional<std::string> group_name_;
  std::optional<std::unordered_set<int>> instance_ids_;
  std::optional<std::vector<std::string>> per_instance_names_;

  // internal, temporary
  int n_instances_;
  std::unique_ptr<SelectorFlagsParser> selector_options_parser_;
  std::unique_ptr<IdAllocator>& id_allocator_;
  /**
   * all_args are parsed, and separated into cmd_args and selector args
   */
  bool selector_args_separated_;
};

}  // namespace selector
}  // namespace cuttlefish
