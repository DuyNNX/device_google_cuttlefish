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

#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/result.h"

namespace cuttlefish {
namespace selector {

struct SeparatedArguments {
  std::vector<std::string> before_selector_opts;
  std::vector<std::string> selector_specific;
  std::vector<std::string> after_selector_opts;
};

/**
 * takes cmdline arguments, and separate them into 3 pieces above
 */
Result<SeparatedArguments> SeparateArguments(
    const std::vector<std::string>& args);

/**
 * This class parses the separated SelectorOptions defined in
 * cvd_server.proto.
 *
 * Note that the parsing is from the perspective of syntax.
 *
 * In other words, this does not check the following, for example:
 *  1. If the numeric instance id is duplicated
 *  2. If the group name is already taken
 *
 */
class SelectorFlagsParser {
 public:
  SelectorFlagsParser(const std::vector<std::string>& selector_args,
                      const std::vector<std::string>& cmd_args,
                      const std::unordered_map<std::string, std::string>& envs);

  Result<void> ParseOptions();
  /*
   * Note: name may or may not be valid. A name could be a
   * group name or a device name or an instance name, depending
   * on the context: i.e. the operation.
   *
   * Here, we only check if the name is a qualified token in
   * terms of lexing rules.
   *
   * This does not return CF_ERR only if all selector_args_ can be legitimately
   * consumed.
   */
  std::optional<std::vector<std::string>> Names() const;
  std::optional<std::string> GroupName() const;
  std::optional<std::vector<std::string>> PerInstanceNames() const;
  const auto& SubstringQueries() const { return substring_queries_; }
  const std::unordered_set<unsigned>& InstanceIds() const {
    return instance_ids_;
  }
  unsigned NumInstances() const {
    return (num_instances_ ? num_instances_.value() : 1);
  }

 private:
  bool IsValidName(const std::string& name) const;
  Result<bool> FindSubstringsToMatch();
  Result<void> HandleNameOpts(const std::optional<std::string>& names,
                              const std::optional<std::string>& device_names,
                              const std::optional<std::string>& group_name,
                              const std::optional<std::string>& instance_names);
  Result<void> HandleNames(const std::optional<std::string>& names);
  Result<void> HandleDeviceNames(
      const std::optional<std::string>& device_names);
  Result<void> HandleInstanceNames(
      const std::optional<std::string>& per_instance_names);
  Result<void> HandleGroupName(const std::optional<std::string>& group_name);
  Result<void> HandleInstanceIds(
      const std::optional<std::string>& num_instances,
      const std::optional<std::string>& instance_nums,
      const std::optional<std::string>& base_instance_num);
  Result<std::unordered_set<unsigned>> InstanceFromEnvironment();
  bool parsed_;
  bool passed_;

  // Note that --name could be either group_name, device_name, or
  // instance name depending on the context/operation.
  // Thus, we defer the decision.
  std::optional<std::vector<std::string>> names_;
  std::optional<std::string> group_name_;
  std::optional<std::vector<std::string>> instance_names_;
  std::unordered_set<std::string> substring_queries_;
  /**
   * The set of instance nums guessed based on flags, CUTTLEFISH_INSTANCE,
   * and the USER name.
   *
   * It does not use a default instance id, though.
   */
  std::unordered_set<unsigned> instance_ids_;
  unsigned num_instances_;

  std::vector<std::string> selector_args_;
  std::vector<std::string> cmd_args_;
  std::unordered_map<std::string, std::string> envs_;
  std::vector<Flag> flags_;
};

}  // namespace selector
}  // namespace cuttlefish
