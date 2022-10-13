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

#include <algorithm>

#include <android-base/strings.h>

#include "host/commands/cvd/selector/instance_database_utils.h"
#include "host/commands/cvd/selector/selector_constants.h"
#include "host/commands/cvd/selector/selector_option_parser_utils.h"

namespace cuttlefish {
namespace selector {

Result<SelectorFlagsParser> SelectorFlagsParser::ConductSelectFlagsParser(
    const std::vector<std::string>& args) {
  SelectorFlagsParser parser(args);
  CF_EXPECT(parser.ParseOptions(), "selector option flag parsing failed.");
  return {std::move(parser)};
}

SelectorFlagsParser::SelectorFlagsParser(const std::vector<std::string>& args)
    : args_(args) {}

std::optional<std::vector<std::string>> SelectorFlagsParser::Names() const {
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
    CF_EXPECT(HandleDeviceNames(names));
    return {};
  }

  for (const auto& name : name_list) {
    if (!IsValidDeviceName(name)) {
      CF_EXPECT(HandleInstanceNames(names));
      return {};
    }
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
  std::optional<std::string> joined_instance_names =
      android::base::Join(instance_names, ",");
  CF_EXPECT(HandleInstanceNames(joined_instance_names));
  return {};
}

Result<void> SelectorFlagsParser::HandleNameOpts(
    const NameFlagsParam& name_flags) {
  const std::optional<std::string>& names = name_flags.names;
  const std::optional<std::string>& device_names = name_flags.device_names;
  const std::optional<std::string>& group_name = name_flags.group_name;
  const std::optional<std::string>& instance_names = name_flags.instance_names;

  CF_EXPECT(VerifyNameOptions(
      VerifyNameOptionsParam{.name = names,
                             .device_name = device_names,
                             .group_name = group_name,
                             .per_instance_name = instance_names}));

  if (device_names) {
    CF_EXPECT(HandleDeviceNames(device_names));
    return {};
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
  CF_EXPECT(!name_list.empty(), "--name must be given with an non-empty value");

  for (const auto& name : name_list) {
    CF_EXPECT(IsValidName(name));
  }

  auto is_all_device_names = std::all_of(
      name_list.cbegin(), name_list.cend(),
      [](const std::string& name) { return IsValidDeviceName(name); });
  if (is_all_device_names) {
    CF_EXPECT(HandleDeviceNames(names));
    return {};
  }

  // see above, name_list is not empty
  std::string first_element = name_list.front();
  if (name_list.size() > 1 || !IsValidGroupName(first_element)) {
    CF_EXPECT(HandleInstanceNames(names));
    return {};
  }

  names_ = std::move(name_list);
  return {};
}

Result<void> SelectorFlagsParser::ParseOptions() {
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
    CF_EXPECT(FilterCompatFlag(args_, flag_name, value));
  }

  NameFlagsParam name_flags_param{
      .names = key_optional_map[kNameOpt],
      .device_names = key_optional_map[kDeviceNameOpt],
      .group_name = key_optional_map[kGroupNameOpt],
      .instance_names = key_optional_map[kInstanceNameOpt]};
  CF_EXPECT(HandleNameOpts(name_flags_param));

  if (args_.empty()) {
    return {};
  }
  substring_queries_ = CF_EXPECT(FindSubstringsToMatch());
  return {};
}

/*
 * The remaining arguments must be like:
 *  substr0 substr1,substr2,subtr3 ...
 */
Result<std::unordered_set<std::string>>
SelectorFlagsParser::FindSubstringsToMatch() {
  std::unordered_set<std::string> substring_queries;
  const auto args_size = args_.size();
  for (int i = 0; i < args_size; i++) {
    /*
     * Logically, the order does not matter. The reason why we start from
     * behind is that pop_back() of a vector is much cheaper than pop_front()
     */
    const auto& substring = args_.back();
    auto tokens = android::base::Split(substring, ",");
    for (const auto& t : tokens) {
      if (t.empty()) {
        continue;
      }
      substring_queries.insert(t);
    }
    args_.pop_back();
  }
  return {substring_queries};
}

bool SelectorFlagsParser::IsValidName(const std::string& name) const {
  return IsValidGroupName(name) || IsValidInstanceName(name) ||
         IsValidDeviceName(name);
}

}  // namespace selector
}  // namespace cuttlefish
