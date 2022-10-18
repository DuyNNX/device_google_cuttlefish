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

#include "host/commands/cvd/selector/selector_cmdline_parser.h"

#include <numeric>
#include <regex>

#include <android-base/parseint.h>
#include <android-base/strings.h>

#include "host/commands/cvd/selector/instance_database_utils.h"
#include "host/commands/cvd/selector/selector_constants.h"
#include "host/commands/cvd/selector/selector_option_parser_utils.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/instance_nums.h"

namespace cuttlefish {
namespace selector {

SelectorFlagsParser::SelectorFlagsParser(
    const std::vector<std::string>& selector_args,
    const std::vector<std::string>& cmd_args,
    const std::unordered_map<std::string, std::string>& envs)
    : parsed_(false),
      passed_(false),
      selector_args_(selector_args),
      cmd_args_(cmd_args),
      envs_(envs) {}

const std::optional<std::vector<std::string>>& SelectorFlagsParser::Names()
    const {
  return names_;
}

std::optional<std::string> SelectorFlagsParser::GroupName() const {
  return group_name_;
}

std::optional<std::vector<std::string>> SelectorFlagsParser::PerInstanceNames()
    const {
  return instance_names_;
}

Result<void> SelectorFlagsParser::HandleNames(
    const std::optional<std::string>& names) {
  CF_EXPECT(names && !names.value().empty());

  auto name_list = CF_EXPECT(SeparateButWithNoEmptyToken(names.value(), ","));

  // see if they are all device_name
  if (IsValidDeviceName(*name_list.cbegin())) {
    return HandleDeviceNames(names);
  }

  auto itr = std::find_if(
      name_list.cbegin(), name_list.cend(),
      [](const std::string& name) { return !IsValidGroupName(name); });
  if (itr != name_list.end()) {
    // there is a "name" that is eligible for per_instance_name but not for
    // group_name.
    return HandleInstanceNames(names);
  }

  names_ = std::move(name_list);
  return {};
}

Result<void> SelectorFlagsParser::HandleInstanceNames(
    const std::optional<std::string>& per_instance_names) {
  CF_EXPECT(per_instance_names && !per_instance_names.value().empty());

  auto instance_names =
      CF_EXPECT(SeparateButWithNoEmptyToken(per_instance_names.value(), ","));
  for (const auto& instance_name : instance_names) {
    CF_EXPECT(IsValidInstanceName(instance_name));
  }
  std::unordered_set<std::string> duplication_check{instance_names.cbegin(),
                                                    instance_names.cend()};
  CF_EXPECT(duplication_check.size() == instance_names.size());
  instance_names_ = std::move(instance_names);
  return {};
}

Result<void> SelectorFlagsParser::HandleGroupName(
    const std::optional<std::string>& group_name) {
  CF_EXPECT(group_name && !group_name.value().empty());
  CF_EXPECT(IsValidGroupName(group_name.value()));
  group_name_ = group_name.value();
  return {};
}

Result<void> SelectorFlagsParser::HandleDeviceNames(
    const std::optional<std::string>& device_names) {
  CF_EXPECT(device_names && !device_names.value().empty());

  auto device_name_list =
      CF_EXPECT(SeparateButWithNoEmptyToken(device_names.value(), ","));
  std::unordered_set<std::string> group_names;
  std::vector<std::string> instance_names;
  for (const auto& device_name : device_name_list) {
    CF_EXPECT(IsValidDeviceName(device_name));
    auto [group, instance] = CF_EXPECT(SplitDeviceName(device_name));
    CF_EXPECT(IsValidGroupName(group) && IsValidInstanceName(instance));
    group_names.insert(group);
    instance_names.emplace_back(instance);
  }
  CF_EXPECT(group_names.size() <= 1, "Group names in --device_name options"
                                         << " must be same across devices.");
  group_name_ = *(group_names.cbegin());
  return HandleInstanceNames(
      std::optional<std::string>(android::base::Join(instance_names, ",")));
}

Result<void> SelectorFlagsParser::HandleNameOpts(
    const std::optional<std::string>& names,
    const std::optional<std::string>& device_names,
    const std::optional<std::string>& group_name,
    const std::optional<std::string>& instance_names) {
  CF_EXPECT(VerifyNameOptions(names, device_names, group_name, instance_names));

  if (device_names) {
    return HandleDeviceNames(device_names);
  }

  if (group_name) {
    CF_EXPECT(HandleGroupName(group_name));
  }

  if (instance_names) {
    CF_EXPECT(HandleInstanceNames(instance_names));
  }

  if (!names) {
    return {};
  }

  auto name_list = android::base::Split(names.value(), ",");
  for (const auto& name : name_list) {
    CF_EXPECT(IsValidName(name));
  }

  auto non_device_name_itr = std::find_if(
      name_list.cbegin(), name_list.cend(),
      [](const std::string& name) { return !IsValidDeviceName(name); });
  if (non_device_name_itr == name_list.end()) {
    return HandleDeviceNames(names);
  }

  if (name_list.size() > 1) {
    return HandleInstanceNames(names);
  }

  auto non_group_name_itr = std::find_if(
      name_list.cbegin(), name_list.cend(),
      [](const std::string& name) { return !IsValidGroupName(name); });

  if (non_group_name_itr != name_list.end()) {
    CF_EXPECT(IsValidInstanceName(*non_group_name_itr));
    return HandleInstanceNames(names);
  }

  names_ = std::move(name_list);
  return {};
}

static Result<std::optional<unsigned>> TrySetFromCuttlefishInstance(
    const std::string& cuttlefish_instance) {
  if (cuttlefish_instance.empty()) {
    return std::nullopt;
  }
  std::int32_t temp = 0;
  CF_EXPECT(android::base::ParseInt(cuttlefish_instance, &temp),
            "CUTTLEFISH_INSTANCE is given but ill-formatted.");
  return std::optional<unsigned>(static_cast<unsigned>(temp));
}

static std::optional<unsigned> TrySetFromUser(const std::string& user) {
  if (user.empty() || !android::base::StartsWith(user, kVsocUserPrefix)) {
    return std::nullopt;
  }
  auto vsoc_num = user.substr(std::string(kVsocUserPrefix).size());
  std::int32_t vsoc_id = 0;
  if (!android::base::ParseInt(vsoc_num, &vsoc_id) || vsoc_id <= 0) {
    return std::nullopt;
  }
  return static_cast<unsigned>(vsoc_id);
}

Result<std::unordered_set<unsigned>>
SelectorFlagsParser::InstanceFromEnvironment() {
  // see the logic in cuttlefish::InstanceFromEnvironment()
  // defined in host/libs/config/cuttlefish_config.cpp
  std::unordered_set<unsigned> nums;
  std::optional<unsigned> base;
  if (envs_.find(kCuttlefishInstanceEnvVarName) != envs_.end()) {
    base = CF_EXPECT(
        TrySetFromCuttlefishInstance(envs_.at(kCuttlefishInstanceEnvVarName)));
  }
  if (!base && envs_.find("USER") != envs_.end()) {
    base = TrySetFromUser(envs_.at("USER"));
  }
  if (!base) {
    return std::unordered_set<unsigned>{};
  }
  for (unsigned i = 0; i != num_instances_; i++) {
    nums.insert(static_cast<unsigned>(base.value() + i));
  }
  return nums;
}

Result<void> SelectorFlagsParser::HandleInstanceIds(
    const std::optional<std::string>& num_instances,
    const std::optional<std::string>& instance_nums,
    const std::optional<std::string>& base_instance_num) {
  if (!instance_nums && !base_instance_num) {
    auto instance_ids = CF_EXPECT(InstanceFromEnvironment());
    instance_ids_ = std::move(instance_ids);
    return {};
  }

  std::vector<std::string> id_calculator_args;
  auto set_field = [&id_calculator_args](
                       const std::string& flag_name,
                       const std::optional<std::string>& opt) {
    if (!opt) {
      return;
    }
    id_calculator_args.emplace_back("--" + flag_name);
    id_calculator_args.emplace_back(*opt);
  };

  set_field("num_instances", num_instances);
  set_field("instance_nums", instance_nums);
  set_field("base_instance_num", base_instance_num);

  InstanceNumsCalculator calculator;
  calculator.FromFlags(id_calculator_args);
  auto instance_ids = std::move(CF_EXPECT(calculator.CalculateFromFlags()));

  instance_ids_.clear();
  instance_ids_.insert(instance_ids.begin(), instance_ids.end());
  return {};
}

Result<void> SelectorFlagsParser::ParseOptions() {
  if (parsed_) {
    CF_EXPECT(passed_ == true);
    return {};
  }
  parsed_ = true;
  passed_ = false;

  // Handling name-related options
  std::optional<std::string> names;
  std::optional<std::string> device_name;
  std::optional<std::string> group_name;
  std::optional<std::string> instance_name;

  std::unordered_map<std::string, std::optional<std::string>> key_optional_map =
      {
          {kNameOpt, std::optional<std::string>{}},
          {kDeviceNameOpt, std::optional<std::string>{}},
          {kGroupNameOpt, std::optional<std::string>{}},
          {kInstanceNameOpt, std::optional<std::string>{}},
      };

  for (auto& [flag_name, value] : key_optional_map) {
    // value is set to std::nullopt if parsing failed or no flag_name flag is
    // given.
    FilterCompatFlag(selector_args_, flag_name, value);
  }

  CF_EXPECT(HandleNameOpts(
      key_optional_map[kNameOpt], key_optional_map[kDeviceNameOpt],
      key_optional_map[kGroupNameOpt], key_optional_map[kInstanceNameOpt]));

  std::optional<std::string> num_instances;
  std::optional<std::string> instance_nums;
  std::optional<std::string> base_instance_num;
  // set num_instances as std::nullptr or the value of --num_instances
  FilterCompatFlag(cmd_args_, "num_instances", num_instances);
  FilterCompatFlag(cmd_args_, "instance_nums", instance_nums);
  FilterCompatFlag(cmd_args_, "base_instance_num", base_instance_num);

  // TODO(kwstephenkim): Fix a bug
  // When num_instances, instance_nums, and base_instance_num aren't given
  // the default instance number should depend on
  // --name/device_name/instance_name options. Also, when name-related flags are
  // given, the number of instances should check against instance-id related
  // options
  std::int32_t n_instances = 1;
  if (num_instances) {
    CF_EXPECT(android::base::ParseInt(num_instances.value(), &n_instances));
  }
  num_instances_ = static_cast<unsigned>(n_instances);

  CF_EXPECT(HandleInstanceIds(num_instances, instance_nums, base_instance_num));

  if (selector_args_.empty()) {
    passed_ = true;
    return {};
  }
  passed_ = CF_EXPECT(FindSubstringsToMatch());
  return {};
}

/*
 * The remaining arguments must be like:
 *  ?substr0 ?substr1,substr2,subtr3 ...
 */
Result<bool> SelectorFlagsParser::FindSubstringsToMatch() {
  const auto selector_args_size = selector_args_.size();
  for (int i = 0; i < selector_args_size; i++) {
    /*
     * Logically, the order does not matter. The reason why we start from
     * behind is that pop_back() of a vector is much cheaper than pop_front()
     */
    const auto& substring_match = selector_args_.back();
    CF_EXPECT(substring_match.size() >= 2 && *substring_match.cbegin() == '?');
    auto pattern = substring_match.substr(1);
    auto tokens = android::base::Split(pattern, ",");
    for (const auto& t : tokens) {
      CF_EXPECT(!t.empty(),
                "Empty keyword for substring search is not allowed.");
      substring_queries_.insert(t);
    }
    selector_args_.pop_back();
  }
  return {true};
}

bool SelectorFlagsParser::IsValidName(const std::string& name) const {
  return IsValidGroupName(name) || IsValidInstanceName(name) ||
         IsValidDeviceName(name);
}

}  // namespace selector
}  // namespace cuttlefish
