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

#include "host/commands/cvd/parser_impl/exact_match.h"

#include "common/libs/utils/contains.h"

namespace cuttlefish {

ExactMatchRule::ExactMatchRule(const std::string& name,
                               const std::vector<std::string>& valid_tokens)
    : name_(name), valid_tokens_{valid_tokens} {}

Result<std::unique_ptr<ExactMatchRule>> ExactMatchRule::Create(
    const std::string& name) {
  return CF_EXPECT(ExactMatchRule::Create(name, std::vector<std::string>{}));
}

Result<std::unique_ptr<ExactMatchRule>> ExactMatchRule::Create(
    const std::string& name, const std::vector<std::string>& valid_tokens) {
  ExactMatchRule* new_rule_raw = new ExactMatchRule(name, valid_tokens);
  std::unique_ptr<ExactMatchRule> new_rule(new_rule_raw);
  CF_EXPECT(new_rule != nullptr, "Memory allocation failed for ExactMatchRule");
  return new_rule;
}

void ExactMatchRule::AddValidTokens(
    const std::vector<std::string>& new_tokens) {
  for (const auto& new_token : new_tokens) {
    if (Contains(valid_tokens_, new_token)) {
      continue;
    }
    valid_tokens_.push_back(new_token);
  }
}

ExactMatchRule::~ExactMatchRule() {}

Result<ExactMatchRule::RuleMatchTreeNodePtr> ExactMatchRule::AnalyzeSyntax(
    std::deque<std::string>& input_tokens) {
  CF_EXPECT(!input_tokens.empty(), "ExactMatchRule requires at least 1 token.");
  auto input = input_tokens.front();
  CF_EXPECT(Contains(valid_tokens_, input),
            input << " doesn't match with ExactMatchRule \"" << Name() << "\"");
  RuleMatchTreeNode<cvd_common::Args, std::string>* match_tree_node =
      new RuleMatchTreeNode<cvd_common::Args, std::string>(
          {this, {}, cvd_common::Args{input}});
  auto output =
      std::unique_ptr<RuleMatchTreeNode<cvd_common::Args, std::string>>(
          match_tree_node);
  CF_EXPECT(output != nullptr, "RuleMatchTreeNode memory allocation failed.");
  input_tokens.pop_front();
  return output;
}

std::string ExactMatchRule::Name() const { return name_; }

}  // namespace cuttlefish
