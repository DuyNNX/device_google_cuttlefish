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

#include <deque>
#include <memory>
#include <sstream>
#include <vector>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/common_utils.h"
#include "host/commands/cvd/parser_impl/rule.h"

namespace cuttlefish {

/**
 * A ParallelRule is an Or-decomposition of subrools
 *
 * E.g. Imagine the following rule
 *  P:
 *    "T" P
 *    "T"
 *
 */
template <typename RuleMatch, typename Token>
class ParallelRule : public Rule<RuleMatch, Token> {
 public:
  using RuleMatchTreeNodePtr =
      std::unique_ptr<RuleMatchTreeNode<RuleMatch, Token>>;
  using RulePtr = Rule<RuleMatch, Token>*;
  using SequenceOfRules = std::vector<RulePtr>;

  ~ParallelRule() override {}
  std::string Name() const override { return name_; }
  Result<RuleMatchTreeNodePtr> AnalyzeSyntax(
      std::deque<Token>& input_tokens) override {
    RuleMatchTreeNodePtr sub_ast_node;
    std::deque<Token> leftover;
    for (auto& sequence_of_rules : sub_rules_) {
      std::deque<Token> copied_inputs{input_tokens};
      auto result = TryAnalyzeSyntax(sequence_of_rules, copied_inputs);
      if (!result.ok()) {
        continue;
      }
      if (sub_ast_node) {
        std::stringstream error_msg;
        error_msg << name_
                  << " matches with multiple rules including:" << std::endl
                  << "1. " << sub_ast_node->Name() << std::endl
                  << "2. " << (*result)->Name();
        // ambiguity check
        if (!allows_ambiguity_) {
          return CF_ERR(error_msg.str());
        }
        LOG(ERROR) << error_msg.str();
        LOG(ERROR) << "We have taken " << sub_ast_node->Name();
        continue;
      }
      sub_ast_node = std::move(*result);
      leftover = std::move(copied_inputs);
    }
    input_tokens = std::move(leftover);
    return sub_ast_node;
  }

  static Result<std::unique_ptr<ParallelRule>> Create(
      const std::string& name, const bool allows_ambiguity,
      const std::vector<SequenceOfRules>& rules) {
    ParallelRule* new_parallel_rule_raw =
        new ParallelRule(name, allows_ambiguity, rules);
    auto new_parallel_rule =
        std::unique_ptr<ParallelRule>(new_parallel_rule_raw);
    CF_EXPECT(new_parallel_rule != nullptr,
              "Memory allocation failed for ParallelRule");
    for (const auto& sequence_rule : rules) {
      // if you want nil, define a terminal rule
      CF_EXPECT(!sequence_rule.empty(),
                "The sequence rule to reduce " << name << " cannot be empty");
      // prevent left-recursive
      RulePtr first = sequence_rule.front();
      CF_EXPECT(first != nullptr);
      CF_EXPECT(first->Name() != name,
                "Left recursive is not supported at the moment.");
    }
    return new_parallel_rule;
  }

  static Result<std::unique_ptr<ParallelRule>> Create(
      const std::string& name, const bool allows_ambiguity) {
    return CF_EXPECT(Create(name, allows_ambiguity, {}));
  }

  ParallelRule& AddRules(const SequenceOfRules& rule) {
    sub_rules_.push_back(rule);
    return *this;
  }

  ParallelRule& AddRules(const std::vector<SequenceOfRules>& rules) {
    sub_rules_.insert(sub_rules_.end(), rules.cbegin(), rules.cend());
    return *this;
  }

 private:
  ParallelRule(const std::string& name, const bool allows_ambiguity,
               const std::vector<SequenceOfRules>& rules)
      : name_{name}, allows_ambiguity_(allows_ambiguity), sub_rules_{rules} {}
  ParallelRule(const std::string& name, const bool allows_ambiguity)
      : name_{name}, allows_ambiguity_(allows_ambiguity) {}

  Result<RuleMatchTreeNodePtr> TryAnalyzeSyntax(
      SequenceOfRules& sequence_of_rules, std::deque<Token>& input_tokens) {
    RuleMatchTreeNode<RuleMatch, Token>* new_root_node_raw =
        new RuleMatchTreeNode<RuleMatch, Token>{this, {}};
    RuleMatchTreeNodePtr new_root_node{new_root_node_raw};
    CF_EXPECT(new_root_node != nullptr,
              "Failed to allocate memory for RuleMatchTreeNode");
    for (auto* rule : sequence_of_rules) {
      RuleMatchTreeNodePtr sub_rule_match_ast_node =
          CF_EXPECT(rule->AnalyzeSyntax(input_tokens),
                    "Failed to parse " << rule->Name());
      CF_EXPECT(sub_rule_match_ast_node != nullptr,
                "Parsing " << rule->Name() << " returned nullptr");
      auto& child_nodes = new_root_node->GetChildren();
      child_nodes.push_back(std::move(sub_rule_match_ast_node));
    }
    return new_root_node;
  }

  std::string name_;
  const bool allows_ambiguity_;
  std::vector<SequenceOfRules> sub_rules_;
};

}  // namespace cuttlefish
