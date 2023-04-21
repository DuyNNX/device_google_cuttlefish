/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include <functional>
#include <memory>

#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/result.h"
#include "host/commands/cvd/parser_impl/rule.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

/**
 * Rules that matches against the list of gflags-compatible flags.
 *
 * During the syntax analysis, the AnalyzeSyntax() routine does not call
 * setters of any flag.
 */
class GflagMatchRule : public Rule<cvd_common::Args, std::string> {
 public:
  using RuleMatchTreeNodePtr =
      Rule<cvd_common::Args, std::string>::RuleMatchTreeNodePtr;

  ~GflagMatchRule() override;

  std::string Name() const override;
  Result<RuleMatchTreeNodePtr> AnalyzeSyntax(
      const std::vector<std::string>& input_tokens) override;

  static Result<std::unique_ptr<GflagMatchRule>> Create(
      const std::string& name, const std::vector<Flag>& flags);
  static Result<std::unique_ptr<GflagMatchRule>> Create(const std::string& name,
                                                        const Flag&);

 private:
  GflagMatchRule(const std::string& name, const std::vector<Flag>&);
  // returns RuleMatch, which is specialized as cvd_common::Args
  Result<cvd_common::Args> MatchAsMuchAsPossible(
      std::vector<std::string>& input_tokens,
      const std::map<int, std::vector<Flag*>>& token_count_flag_map);

  const std::string name_;
  // the original flags
  std::vector<Flag> original_flags_in_order_;
};

}  // namespace cuttlefish
