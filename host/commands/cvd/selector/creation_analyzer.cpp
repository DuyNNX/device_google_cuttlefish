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

#include <algorithm>
#include <regex>
#include <set>
#include <string>

#include <android-base/parseint.h>
#include <android-base/strings.h>

#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/users.h"
#include "host/commands/cvd/selector/instance_database_utils.h"
#include "host/commands/cvd/selector/selector_cmdline_parser.h"
#include "host/commands/cvd/selector/selector_constants.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace selector {

CreationAnalyzer::CreationAnalyzer(
    const std::vector<std::string>& cmd_args,
    const std::unordered_map<std::string, std::string>& envs,
    const std::vector<std::string>& selector_args,
    const std::optional<ucred>& credential,
    InstanceLockFileManager& instance_file_lock_manager)
    : cmd_args_(cmd_args),
      envs_(envs),
      selector_args_(selector_args),
      credential_(credential),
      selector_options_parser_{selector_args, cmd_args, envs},
      instance_file_lock_manager_{instance_file_lock_manager} {}

/*
 * Attempts to acquire all instance lock files in the pool, and returns
 * whatever actually are acquired
 */
template <typename Pool>
Result<std::vector<InstanceLockFile>> CreationAnalyzer::AttemptToAcquireAsMany(
    const Pool& id_pool) {
  std::vector<InstanceLockFile> acquired_file_locks;
  for (const auto id : id_pool) {
    int id_as_int = static_cast<int>(id);
    auto lock =
        CF_EXPECT(instance_file_lock_manager_.TryAcquireLock(id_as_int));
    if (!lock) {
      continue;
    }
    auto status = CF_EXPECT(lock.value().Status());
    if (status != InUseState::kNotInUse) {
      continue;
    }
    acquired_file_locks.emplace_back(std::move(lock.value()));
  }
  return acquired_file_locks;
}

/*
 * TODO(kwstephenkim): consider to make another version for set/unordered_set
 *
 * std::find could be a linear search, which is okay if the number of elements
 * is small. However, we could consider to use set/unordered_set::find() if
 * Container is unordered_set or set.
 */
template <typename Container, typename T>
static bool Contains(Container&& container, T&& t) {
  auto itr = std::find(container.begin(), container.end(), std::forward<T>(t));
  return itr != container.end();
}

/*
 * Saves file_lock in the id_pool only when its id is in the id_pool
 *
 * The saved InstanceLockFile will be returned in the set. Others will be
 * discarded, which effectively means releasing the instance lock file.
 */
template <typename Pool>
static Result<std::vector<InstanceLockFile>> FilterById(
    const Pool& id_pool, std::vector<InstanceLockFile>& acquired_file_locks) {
  std::vector<InstanceLockFile> filtered_file_locks;
  while (!acquired_file_locks.empty()) {
    auto first_elem_itr = acquired_file_locks.begin();
    auto lock = std::move(*first_elem_itr);
    acquired_file_locks.erase(first_elem_itr);
    if (Contains(id_pool, lock.Instance())) {
      filtered_file_locks.emplace_back(std::move(lock));
    }
  }
  CF_EXPECT(filtered_file_locks.size() == id_pool.size());
  return filtered_file_locks;
}

Result<std::vector<InstanceLockFile>>
CreationAnalyzer::AnalyzeInstanceIdsWithLockInternal() {
  CF_EXPECT(selector_options_parser_.ParseOptions(),
            "Selector option syntax parsing failed.");

  const auto n_instances = selector_options_parser_.NumInstances();
  auto requested_instance_ids = selector_options_parser_.InstanceIds();
  const std::set<int>& ever_available_ids =
      CF_EXPECT(instance_file_lock_manager_.AllPotentialInstanceNums());
  for (auto const id : requested_instance_ids) {
    CF_EXPECT(ever_available_ids.find(id) != ever_available_ids.end(),
              std::to_string(id) << " is not allowed.");
  }

  auto acquired_all_file_locks =
      CF_EXPECT(AttemptToAcquireAsMany(ever_available_ids));
  if (!requested_instance_ids.empty()) {
    auto result =
        CF_EXPECT(FilterById(requested_instance_ids, acquired_all_file_locks));
    return result;
  }

  std::vector<unsigned> id_pool;
  for (const auto& file_lock : acquired_all_file_locks) {
    id_pool.emplace_back(static_cast<unsigned>(file_lock.Instance()));
  }
  IdAllocator unique_id_allocator = IdAllocator::New(id_pool);

  auto n_consecutive_ids =
      unique_id_allocator.UniqueConsecutiveItems(n_instances);
  CF_EXPECT(n_consecutive_ids != std::nullopt, "Unique ID allocation failed.");
  auto result =
      CF_EXPECT(FilterById(n_consecutive_ids.value(), acquired_all_file_locks));
  return result;
}

static Result<std::vector<PerInstanceInfo>> GenerateInstanceInfo(
    const std::optional<std::vector<std::string>>& per_instance_names_opt,
    std::vector<InstanceLockFile>& instance_file_locks) {
  std::vector<std::string> per_instance_names;
  if (per_instance_names_opt) {
    per_instance_names = std::move(per_instance_names_opt.value());
  } else {
    for (const auto& instance_file_lock : instance_file_locks) {
      per_instance_names.emplace_back(
          std::to_string(instance_file_lock.Instance()));
    }
  }
  CF_EXPECT(per_instance_names.size() == instance_file_locks.size());
  std::vector<PerInstanceInfo> instance_info;
  for (int i = 0; i < per_instance_names.size(); i++) {
    InstanceLockFile i_th_file_lock = std::move(instance_file_locks[i]);
    const auto& instance_name = per_instance_names[i];
    instance_info.emplace_back(static_cast<unsigned>(i_th_file_lock.Instance()),
                               instance_name, std::move(i_th_file_lock));
  }
  instance_file_locks.clear();
  return instance_info;
}

Result<std::vector<PerInstanceInfo>>
CreationAnalyzer::AnalyzeInstanceIdsWithLock() {
  auto instance_ids_with_lock = CF_EXPECT(AnalyzeInstanceIdsWithLockInternal());
  auto instance_file_locks = CF_EXPECT(GenerateInstanceInfo(
      selector_options_parser_.PerInstanceNames(), instance_ids_with_lock));
  return instance_file_locks;
}

static bool IsCvdStart(const std::vector<std::string>& args) {
  if (args.empty()) {
    return false;
  }
  if (args[0] == "start") {
    return true;
  }
  return (args.size() > 1 && args[1] == "start");
}

Result<GroupCreationInfo> CreationAnalyzer::Analyze() {
  CF_EXPECT(IsCvdStart(cmd_args_),
            "CreationAnalyzer::Analyze() is for cvd start only.");

  auto instance_info = CF_EXPECT(AnalyzeInstanceIdsWithLock());
  group_name_ = CF_EXPECT(AnalyzeGroupName());
  home_ = CF_EXPECT(AnalyzeHome());
  CF_EXPECT(envs_.find(kAndroidHostOut) != envs_.end());
  host_artifacts_path_ = envs_.at(kAndroidHostOut);
  const auto& host_out = host_artifacts_path_;

  GroupCreationInfo report = {.home = home_,
                              .host_artifacts_path = host_out,
                              .group_name = group_name_,
                              .instances = std::move(instance_info),
                              .args = cmd_args_,
                              .envs = envs_};
  return report;
}

Result<std::string> CreationAnalyzer::AnalyzeGroupName() const {
  if (selector_options_parser_.GroupName()) {
    return selector_options_parser_.GroupName().value();
  }
  if (!selector_options_parser_.Names()) {
    return GenDefaultGroupName();
  }
  auto&& names = selector_options_parser_.Names().value();
  CF_EXPECT(names.size() == 1,
            "If there were multiple names in --names, they should have been "
                << "interpreted in SelectorFlagsParser as --instance_names");
  // whether Name() is a group or instance name?
  // In "start", we take it as a group name
  return *(names.cbegin());
}

Result<std::string> CreationAnalyzer::AnalyzeHome() const {
  CF_EXPECT(credential_ != std::nullopt,
            "Credential is necessary for cvd start.");
  auto system_wide_home =
      CF_EXPECT(SystemWideUserHome(credential_.value().uid));
  if (envs_.find("HOME") != envs_.end() &&
      envs_.at("HOME") != system_wide_home) {
    // explicitly overridden by the user
    return envs_.at("HOME");
  }
  CF_EXPECT(!group_name_.empty(),
            "To auto-generate HOME, the group name is a must.");
  std::string auto_generated_home{kParentOfDefaultHomeDirectories};
  auto_generated_home.append("/" + group_name_);
  return auto_generated_home;
}

}  // namespace selector
}  // namespace cuttlefish
