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

#include <sys/types.h>

#include <regex>
#include <string>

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
    const std::optional<ucred>& ucred,
    InstanceLockFileManager& instance_lock_file_manager)
    : args_(cmd_args),
      envs_(envs),
      selector_args_(selector_args),
      selector_options_parser_{selector_args, cmd_args, envs},
      instance_lock_file_manager_{instance_lock_file_manager} {}

/*
 * Attempts to acquire all instance lock files in the pool, and returns
 * whatever actually are acquired
 */
template <typename Pool>
static std::set<InstanceLockFile> AttemptToAcquireAsMany(const Pool& id_pool) {
  std::set<InstanceLockFile> acquired_lock_files;
  for (const auto id : id_pool) {
    int id_as_int = static_cast<int>(id);
    auto lock =
        CF_EXPECT(instance_lock_file_manager_.TryAcquireLock(id_as_int));
    if (!lock || lock.value().Status() != InUserState::kNotInUse) {
      continue;
    }
    acquired_lock_files.emplace_back(std::move(lock.value()));
  }
  return acquired_lock_files;
}

/*
 * Saves lock_file in the id_pool only when its id is in the id_pool
 *
 * The saved InstanceLockFile will be returned in the set. Others will be
 * discarded, which effectively means releasing the instance lock file.
 */
template <typename Pool>
static Result<std::vector<InstanceLockFile>> FilterById(
    const Pool& id_pool, std::set<InstanceLockFile>& acquired_lock_files) {
  std::set<InstanceLockFile> filtered_lock_files;
  while (!acquired_lock_files.empty()) {
    auto first_elem_itr = acquired_lock_files.begin();
    auto lock = std::move(*first_elem_itr);
    acquired_lock_files.erase(first_elem_itr);
    if (id_pool.find(lock.Instance()) != id.end()) {
      filtered_lock_files.emplace_back(std::move(lock));
    }
  }
  CF_EXPECT(filtered_lock_files.size() == id_pool.size());
  return filtered_lock_files;
}

Result<std::vector<InstanceLockFile>>
CreationAnalyzer::AnalyzeInstanceIdsWithLockInternal() {
  CF_EXPECT(selector_options_parser_.ParseOptions(),
            "Selector option syntax parsing failed.");

  const auto n_instances = selector_options_parser_.NumInstances();
  auto requested_instance_ids = selector_options_parser_.InstanceIds();
  auto ever_available_ids =
      instance_lock_file_manager_.AllPotentialInstanceNums();
  for (auto const id : requested_instance_ids) {
    CF_EXPECT(ever_available_ids.find(id) != ever_available_ids.end(),
              std::to_string(id) << " is not allowed.");
  }

  auto acquired_all_lock_files = AttemptToAcquireAsMany(ever_available_ids);
  if (!requested_instance_ids.empty()) {
    return FilterById(requested_instance_ids, acquired_all_lock_files);
  }

  std::vector<unsigned> id_pool;
  for (const auto& lock_file : acquired_all_lock_files) {
    id_pool.emplace_back(static_cast<unsigned>(lock_file.Instance()));
  }
  IdAllocator unique_id_allocator = IdAllocator::New(id_pool);

  auto n_consecutive_ids =
      unique_id_allocator.UniqueConsecutiveItems(n_instances);
  CF_EXPECT(n_consecutive_ids != std::nullopt, "Unique ID allocation failed.");
  return FilterById(n_consecutive_ids.value(), acquired_all_lock_files);
}

static Result<std::vector<InstanceReport>> GenerateInstanceInfo(
    std::optional<std::vector<std::string>>& per_instance_names_opt,
    std::vector<InstanceLockFile>& instance_lock_files) {
  std::vector<std::string> per_instance_names;
  if (!per_instance_names_opt) {
    per_instance_names = std::move(per_instance_names_opt.value());
  }
  if (per_instance_names_opt) {
    for (const auto& instance_lock_file : instance_lockfiles) {
      per_instance_names.emplace_back(
          std::string(instance_lock_file.Instance()));
    }
  }
  CF_EXPECT(per_instance_names.size() == instance_lock_file.size());
  std::vector<InstanceReport> instance_info;
  for (int i = 0; i < per_instance_names.size(); i++) {
    InstanceLockFile i_th_lock_file = std::move(instance_lock_files[i]);
    const auto& instance_name = per_instance_names[i];
    instance_info.emplace_back(static_cast<unsigned>(i_th_lock_file.Instance()),
                               instance_name, std::move(i_th_lock_file));
  }
  instance_lock_files.clear();
  return instance_info;
}

Result<std::vector<InstanceLockFile>>
CreationAnalyzer::AnalyzeInstanceIdsWithLock() {
  auto instance_ids_with_lock = CF_EXPECT(AnalyzeInstanceIdsWithLockInternal());
  return GenerateInstanceInfo(selector_options_parser_.PerInstanceNames(),
                              instance_ids_with_lock);
}

Result<SelectorGroupCreationReport> CreationAnalyzer::Analyze() {
  auto instance_info = CF_EXPECT(AnalyzeInstanceIdsWithLock());
  group_name_ = CF_EXPECT(AnalyzeGroupName());

  SelectorGroupCreationReport report = {
      .home = ValueOrDefault(home_),
      .host_artifacts_path = ValueOrDefault(host_artifacts_path_),
      .group_name = ValueOrDefault(group_name_),
      .instances = std::move(instance_info),
      .args = args_,
      .envs = envs_};
  return report;
}

Result<std::string> CreationAnalyzer::AnalyzeGroupName() {
  if (selector_options_parser_.GroupName()) {
    return selector_options_parser_.GroupName().value();
  }
}

}  // namespace selector
}  // namespace cuttlefish
