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

#include "host/commands/cvd/selector/selector_cvd_flags.h"

#include <numeric>
#include <regex>

#include <android-base/strings.h>

#include "host/commands/cvd/selector/instance_database_utils.h"
#include "host/commands/cvd/selector/selector_constants.h"

namespace cuttlefish {
namespace selector {

SelectorFlagsParser::SelectorFlagsParser(const std::vector<std::string>& args)
    : parsed_(false), passed_(false), args_(args) {}

std::optional<std::string> SelectorFlagsParser::Name() const {
  if (opt_value_map_.find(kNameOpt) == opt_value_map_.end()) {
    return std::nullopt;
  }
  return opt_value_map_.at(kNameOpt);
}

std::optional<std::string> SelectorFlagsParser::GroupName() const {
  if (opt_value_map_.find(kGroupNameField) == opt_value_map_.end()) {
    return std::nullopt;
  }
  return opt_value_map_.at(kGroupNameField);
}

std::optional<std::string> SelectorFlagsParser::PerInstanceName() const {
  if (opt_value_map_.find(kInstanceNameField) == opt_value_map_.end()) {
    return std::nullopt;
  }
  return opt_value_map_.at(kInstanceNameField);
}

/*
 * --name or --device_name should appear alone. And, --group_name and
 * --instance_name can be given together with each other but not with
 * --device_name or --name. No option at all is okay
 *
 */
Result<void> SelectorFlagsParser::HandleNames(
    const std::string& invalid_marker) {
  std::vector<std::string> opts = {kNameOpt, kDeviceNameOpt, kGroupNameField,
                                   kInstanceNameField};
  // delete all invalid_markers
  for (const auto& opt : opts) {
    CF_EXPECT(!opt_value_map_[opt].empty(), "Names cannot be empty");
    if (opt_value_map_[opt] == invalid_marker) {
      opt_value_map_.erase(opt);
    }
  }

  /* the sum of appearance must be 0 or 1
   * we separate the four options into three groups:
   *  {name}, {device_name}, {group_name, instance_name}
   * appearance[i] is whether or not any element in the group
   * was observed in the flags.
   */
  std::vector<size_t> appearance{
      opt_value_map_.count(kNameOpt), opt_value_map_.count(kDeviceNameOpt),
      std::max(opt_value_map_.count(kGroupNameField),
               opt_value_map_.count(kInstanceNameField))};
  const auto sum = std::accumulate(appearance.cbegin(), appearance.cend(), 0);
  CF_EXPECT(sum == 0 || sum == 1,
            "--name, --device_name, --group_name, and/or --instance_name"
                << "options are invalid.");

  if (opt_value_map_.count(kDeviceNameOpt) != 0) {
    return HandleDeviceName();
  }

  if (opt_value_map_.count(kNameOpt) != 0) {
    CF_EXPECT(IsNameValid(opt_value_map_[kNameOpt]));
    return {};
  }

  if (opt_value_map_.count(kGroupNameField)) {
    CF_EXPECT(IsValidGroupName(opt_value_map_[kGroupNameField]));
    return {};
  }

  if (opt_value_map_.count(kInstanceNameField)) {
    CF_EXPECT(IsValidInstanceName(opt_value_map_[kInstanceNameField]));
  }
  return {};
}

// --device_name="cvd-a8" --> --group_name="cvd", --instance_name="a8"
Result<void> SelectorFlagsParser::HandleDeviceName() {
  opt_value_map_.erase(kNameOpt);
  const auto device_name = opt_value_map_[kDeviceNameOpt];
  opt_value_map_.erase(kDeviceNameOpt);
  CF_EXPECT(IsValidDeviceName(device_name));
  auto tokens = android::base::Tokenize(device_name, "-");
  CF_EXPECT(tokens.size() == 2);
  opt_value_map_[kGroupNameField] = tokens.front();
  opt_value_map_[kInstanceNameField] = tokens.back();
  return {};
}

Result<void> SelectorFlagsParser::Parse() {
  if (parsed_) {
    CF_EXPECT(passed_ == true);
    return {};
  }
  parsed_ = true;

  // Gflags parser does not tell if an option is consumed and the value is ""
  // or, the option is not consumed at all.
  const std::string to_replace = "invalid_((replace))";

  // register selector flags
  std::vector<std::string> opts = {
      // TODO(kwstephenkim): more options
      kNameOpt, kDeviceNameOpt, kGroupNameField, kInstanceNameField};
  for (const auto& opt : opts) {
    opt_value_map_[opt] = std::string(to_replace);
    flags_.emplace_back(GflagsCompatFlag(opt, opt_value_map_[opt]));
  }

  CF_EXPECT(ParseFlags(flags_, args_));

  CF_EXPECT(HandleNames(to_replace));

  if (args_.empty()) {
    return {};
  }
  return FindSubstringsToMatch();
}

/*
 * The remaining arguments must be like:
 *  ?substr0 ?substr1,substr2,subtr3 ...
 */
Result<void> SelectorFlagsParser::FindSubstringsToMatch() {
  const auto args_size = args_.size();
  for (int i = 0; i < args_size; i++) {
    /*
     * Logically, the order does not matter. The reason why we start from
     * behind is that pop_back() of a vector is much cheaper than pop_front()
     */
    const auto& substring_match = args_.back();
    CF_EXPECT(substring_match.size() >= 2 && *substring_match.cbegin() == '?');
    auto pattern = substring_match.substr(1);
    auto tokens = android::base::Split(pattern, ",");
    for (const auto& t : tokens) {
      if (t.empty()) {
        continue;
      }
      substring_queries_.insert(t);
    }
    args_.pop_back();
  }
  passed_ = true;
  return {};
}

bool SelectorFlagsParser::IsNameValid(const std::string& name) const {
  return IsValidGroupName(name) || IsValidInstanceName(name) ||
         IsValidDeviceName(name);
}

}  // namespace selector
}  // namespace cuttlefish
