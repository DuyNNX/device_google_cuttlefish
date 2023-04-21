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

#include <string>
#include <vector>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/common_utils.h"

namespace cuttlefish {

template <typename RuleMatch, typename Token>
class Rule {
 public:
  virtual ~Rule() = 0;
  virtual std::string Name() const = 0;
  using RuleMatchVector = std::vector<std::pair<Rule*, RuleMatch>>;
  /**
   * In case of terminal rule, it will return this vector:
   *
   *  {{nullptr, some RuleMatch object}}
   *
   * In case of a non-terminal rule with two terminals,
   *
   *  {{&TermRule1, {{nullptr, some RuleMatch object}}},
   *   {&TermRule2, {{nullptr, another RuleMatch object}}}}
   *
   * In case of a non-terminal rule with one non-terminal and one terminal:
   * {{&TermRule, {{nullptr, some RuleMatch object}}},
   *  {&NonTermRule, the RuleMatchVector corresponding to NonTermRule}}
   *
   */
  virtual Result<RuleMatchVector> AnalyzeSyntax(
      const std::vector<Token>& input_tokens) = 0;
};

template <typename RuleMatch, typename Token>
Rule<RuleMatch, Token>::~Rule() {}

}  // namespace cuttlefish
