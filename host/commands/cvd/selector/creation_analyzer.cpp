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

#include "host/commands/cvd/selector/creation_analyzer.h"

#include <regex>

#include <android-base/parseint.h>
#include <android-base/strings.h>

#include "common/libs/utils/flag_parser.h"
#include "host/commands/cvd/selector/selector_cmdline_parser.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace selector {

CreationAnalyzer::CreationAnalyzer(
    const std::vector<std::string>& cmd_args,
    const std::unordered_map<std::string, std::string>& envs,
    const std::vector<std::string>& selector_args,
    InstanceLockFileManager& instance_lock_file_manager)
    : args_(cmd_args),
      envs_(envs),
      selector_args_(selector_args),
      selector_options_parser_{selector_args, cmd_args, envs},
      instance_lock_file_manager_{instance_lock_file_manager} {}

static Result<std::vector<InstanceLockFile>> AcquireAllUnusedFiles(
    const std::set<int>& possible_ids) {
  std::vector<InstanceLockFile> acquired_set;
  for (const auto id : possible_ids) {
    auto lock_file_opt = TryAcquireLock(id);
    if (!lock_file_opt || lock_file_opt->Status() == InUseState::kInUSe) {
      continue;
    }
    lock_file_opt->Status(InUseState::kInUse);
    acquired_set.emplace_back(std::move(lock_file_opt.value()));
  }
  return acquired_set;
}

Result<bool> CreationAnalyzer::AllocateRequestedIds(
    const std::unordered_set<unsigned>& ids) {
  auto possible_ids = file_lock_manager_.AllInstanceNums();
  for (const auto id : ids) {
    CF_EXPECT(possible_ids.find(id) != possible_ids.end(),
              id << " is beyond what is allowed.");
  }

  std::vector<InstanceLockFile> acquired_set =
      CF_EXPECT(AcquireAllUnusedFiles(possible_ids));
  std::unordered_set<unsigned> acquired_ids;
  for (const auto& lock_file : acquired_set) {
    acquired_ids.insert(static_cast<unsigned>(lock_file.Instance()));
  }
  auto id_allocator = IdAllocator::New(acquired_instance_ids);
  CF_EXPECT(id_allocator->TakeAll(ids),
            "Some of requested IDs are already in use.");
  for (const auto& lock_file : acquired_set) {
    const auto instance_num = lock_file.Instance();
    if (ids.find(static_cast<unsigned>(instance_num)) != ids.end()) {
      continue;
    }
    // release locks, and return them to kNotInuse
    lock_file.Status(InUseState::kNotInUse);
    // how to release locks?
  }

  return true;
}

Result<void> CreationAnalyzer::AnalyzeInstanceIds() {
  CF_EXPECT(selector_options_parser_.ParseOptions(),
            "Selector option syntax parsing failed.");
  if (!selector_options_parser_.InstanceIds().empty()) {
    CF_EXPECT(AllocateRequestdIds(selector_options_parser_.InstanceIds()));
    instance_ids_ = selector_options_parser_.InstanceIds();
    return {};
  }

  // automatically figure the instance ids
  const int n_instances = selector_options_parser_.NumInstances();
  const auto& all_instance_nums = instance_lock_file_manager.AllInstanceNums();
  std::set<int> pool{all_instance_nums};
  auto id_allocator = IdAllocator::New(pool);
  // try to get n_instances consecutive ids
  // if failed, release all
  return {};
}

template <typename T>
static T ValueOrDefault(const std::optional<T>& opt) {
  return opt.value_or(T());
}

Result<SelectorGroupCreationReport> CreationAnalyzer::Analyze() {
  AnalyzeInstanceIds();

  SelectorGroupCreationReport report = {
      .home = ValueOrDefault(home_),
      .host_artifacts_path = ValueOrDefault(host_artifacts_path_),
      .group_name = ValueOrDefault(group_name_),
      .instance_ids = ValueOrDefault(instance_ids_),
      .per_instance_names = ValueOrDefault(per_instance_names_),
      .args = args_,
      .envs = envs_};
  return report;
}

}  // namespace selector
}  // namespace cuttlefish
