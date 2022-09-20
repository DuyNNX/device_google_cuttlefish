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
#include "host/commands/cvd/unique_integer_allocator.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace selector {
namespace {

template <typename T>
std::optional<T> FilterCompatFlag(std::vector<std::string>& args,
                                  const std::string& flag_name) {
  const int args_initial_size = args.size();
  if (args_initial_size == 0) return std::nullopt;
  T value;
  ParseFlags({GflagsCompatFlag(flag_name, value)}, args);
  if (args.size() == args_initial_size) {
    return std::nullopt;
  }
  return {value};
}

bool IsNonNegativeInteger(const std::string& number_string) {
  std::regex regular_expr("[+]*[0-9]+");
  return std::regex_match(number_string, regular_expr);
}

}  // namespace

CreationAnalyzer::CreationAnalyzer(
    const std::vector<std::string>& cmd_args,
    const std::unordered_map<std::string, std::string>& envs,
    const std::vector<std::string>& selector_args,
    std::unique_ptr<IdAllocator>& id_allocator)
    : args_(cmd_args),
      envs_(envs),
      selector_args_(selector_args),
      n_instances_(0),
      id_allocator_(id_allocator),
      selector_args_separated_(true) {}

CreationAnalyzer::CreationAnalyzer(
    const std::vector<std::string>& all_args,
    const std::unordered_map<std::string, std::string>& envs,
    std::unique_ptr<IdAllocator>& id_allocator)
    : args_(all_args),
      envs_(envs),
      n_instances_(0),
      id_allocator_(id_allocator),
      selector_args_separated_(false) {}

Result<void> CreationAnalyzer::AnalyzeInstanceIds() {
  std::vector<Flag> flags;
  const auto instance_nums =
      FilterCompatFlag<std::string>(args_, "instance_nums");
  const auto num_instances =
      FilterCompatFlag<std::int32_t>(args_, "num_instances");
  const auto base_instance_num =
      FilterCompatFlag<std::int32_t>(args_, "base_instance_num");
  // get CUTTLEFISH_INSTANCE
  // check if it's digit if exists
  const std::optional<std::string> cuttlefish_instance =
      (envs_.find(kCuttlefishInstanceEnvVarName) != envs_.end())
          ? std::optional(envs_.at(kCuttlefishInstanceEnvVarName))
          : std::nullopt;

  // calculate number of instances
  std::vector<std::string> instance_ids;
  if (instance_nums) {
    instance_ids = android::base::Split(*instance_nums, ",");
    for (const auto& id_string : instance_ids) {
      CF_EXPECT(IsNonNegativeInteger(id_string),
                "instance_nums contains invalid token.");
    }
    if (num_instances) {
      CF_EXPECT(
          instance_ids.size() == num_instances,
          "Number of tokens in instance_ids does not match num_instances.");
    }
    n_instances_ = instance_ids.size();
  }
  if (!instance_nums && num_instances) {
    n_instances_ = *num_instances;
    CF_EXPECT(n_instances_ > 0);
  }

  // id creation/assignment

  // needs to create automatically?
  if (!instance_nums && !base_instance_num && !cuttlefish_instance) {
    /**
     * TODO(kwstephenkim):
     *  If the branch is old, allocated id should be 1, and
     *  allocation should be always consecutive. If not that's failure.
     */
    instance_ids_ =
        std::move(id_allocator_->AllocateUniqueIntegers(n_instances_));
    CF_EXPECT(instance_ids_ != std::nullopt, "instance id allocation failed");
    return {};
  }

  if (instance_nums) {
    std::unordered_set<int> ids;
    for (const auto& id_string : instance_ids) {
      int id = -1;
      CF_EXPECT(android::base::ParseInt(id_string, &id));
      ids.insert(id);
    }
    instance_ids_ = std::move(ids);
    return {};
  }

  // based on base_instance_num
  int base_num = -1;
  if (!base_instance_num) {
    // must be from CUTTLEFISH_INSTANCE
    CF_EXPECT(cuttlefish_instance != std::nullopt);
    CF_EXPECT(android::base::ParseInt(*cuttlefish_instance, &base_num));
  }
  if (base_instance_num) {
    // override CUTTLEFISH_INSTANCE if any
    base_num = *base_instance_num;
  }

  std::unordered_set<std::int32_t> instance_ids_to_claim;
  // Since c++20, itoa is for static buffers
  for (int i = base_num; i < base_num + n_instances_; i++) {
    instance_ids_to_claim.insert(i);
  }
  CF_EXPECT(id_allocator_->Take(instance_ids_to_claim));
  instance_ids_ = std::move(instance_ids_to_claim);
  return {};
}

Result<void> CreationAnalyzer::SeparateCmdAndSelectorArgs() {
  if (!selector_args_separated_) {
    auto [select_args, cmd_args] = CF_EXPECT(Parse(args_));
    args_ = std::move(cmd_args);
    selector_args_ = std::move(select_args);
  }
  selector_options_parser_ =
      std::make_unique<SelectorFlagsParser>(selector_args_);
  return {};
}

template <typename T>
static T ValueOrDefault(const std::optional<T>& opt) {
  return opt.value_or(T());
}

Result<SelectorGroupCreationReport> CreationAnalyzer::Analyze() {
  SeparateCmdAndSelectorArgs();
  AnalyzeInstanceIds();
  //  CF_EXPECT(selector_options_parser_.Parse());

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
