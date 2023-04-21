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

#include "host/commands/cvd/parser_impl/rule.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

/**
 * Rules that matches exactly one token out of a given valid_tokens_
 *
 * Thus this is treated as a terminal rule.
 */
class ExactMatchRule : public Rule<cvd_common::Args, std::string> {
 public:
  using RuleMatchTreeNodePtr =
      Rule<cvd_common::Args, std::string>::RuleMatchTreeNodePtr;

  std::string Name() const override;
  Result<RuleMatchTreeNodePtr> AnalyzeSyntax(
      const std::vector<std::string>& input_tokens) override;

  ~ExactMatchRule() override;

  static Result<std::unique_ptr<ExactMatchRule>> Create(
      const std::string& name);
  static Result<std::unique_ptr<ExactMatchRule>> Create(
      const std::string& name, const std::vector<std::string>&);
  void AddValidTokens(const std::vector<std::string>& new_tokens);

 private:
  ExactMatchRule(const std::string& name, const std::vector<std::string>&);

  const std::string name_;
  std::vector<std::string> valid_tokens_;
};

}  // namespace cuttlefish
