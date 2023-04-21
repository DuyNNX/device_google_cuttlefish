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
#include <string>
#include <vector>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/common_utils.h"
#include "host/commands/cvd/parser_impl/rule.h"

namespace cuttlefish {

/**
 * A SequenceRule is a sequence of rules.
 *
 * E.g.
 *  S := N "+" S
 *  where S is a sequence of rules that is respectively a non-terminal
 *  rule N, terminal symbol "+", and a non-terminal rule S.
 *
 */
template <typename RuleMatch, typename Token>
class SequenceRule : public Rule<RuleMatch, Token> {
 public:
  using RuleMatchTreeNodePtr =
      std::unique_ptr<RuleMatchTreeNode<RuleMatch, Token>>;
  ~SequenceRule() override {}
  std::string Name() const override { return name_; }
  Result<RuleMatchTreeNodePtr> AnalyzeSyntax(
      std::deque<Token>& input_tokens) override {
    // create an output root AST node
    RuleMatchTreeNode<RuleMatch, Token>* new_sub_tree_root_raw =
        new RuleMatchTreeNode<RuleMatch, Token>(this, {});
    RuleMatchTreeNodePtr new_sub_tree_root(new_sub_tree_root_raw);
    CF_EXPECT(new_sub_tree_root != nullptr,
              "Failed to allocate memory for RuleMatchTreeNode");

    std::deque<Token> input_copy{input_tokens};
    for (auto* sub_rule : sub_rules_) {
      std::cout << "Parsing " << sub_rule->Name() << " with " << input_copy
                << std::endl;
      RuleMatchTreeNodePtr sub_rule_match_ast_node =
          CF_EXPECT(sub_rule->AnalyzeSyntax(input_copy),
                    "Failed to parse " << sub_rule->Name());
      CF_EXPECT(sub_rule_match_ast_node != nullptr,
                "Parsing " << sub_rule->Name() << " returned nullptr");
      auto& child_nodes = new_sub_tree_root->GetChildren();
      child_nodes.push_back(std::move(sub_rule_match_ast_node));
    }
    input_tokens = std::move(input_copy);
    return new_sub_tree_root;
  }

  static Result<std::unique_ptr<SequenceRule>> Create(
      const std::string& name,
      const std::vector<Rule<RuleMatch, Token>*>& rules) {
    SequenceRule* new_seq_rule_raw = new SequenceRule(name, rules);
    auto new_seq_rule = std::unique_ptr<SequenceRule>(new_seq_rule_raw);
    CF_EXPECT(new_seq_rule != nullptr,
              "Memory allocation failed for SequenceRule");
    for (const auto* rule : rules) {
      if (name != rule->Name()) {
        continue;
      }
      CF_EXPECT(rule == new_seq_rule.get(),
                "SequenceRule::Create(name, rules) only allows non-recursive"
                " non-terminal symbols. Use AppendRules() for recursive ones.");
    }
    return new_seq_rule;
  }

  static Result<std::unique_ptr<SequenceRule>> Create(const std::string& name) {
    std::vector<Rule<RuleMatch, Token>*> rules;
    return CF_EXPECT(Create(name, rules));
  }

  SequenceRule& AppendRules(Rule<RuleMatch, Token> const* rule) {
    sub_rules_.push_back(rule);
    return *this;
  }

  SequenceRule& AppendRules(const std::vector<Rule<RuleMatch, Token>*>& rules) {
    sub_rules_.insert(sub_rules_.end(), rules.cbegin(), rules.cend());
    return *this;
  }

 private:
  SequenceRule(const std::string& name,
               const std::vector<Rule<RuleMatch, Token>*>& rules)
      : name_{name}, sub_rules_{rules} {}
  SequenceRule(const std::string& name) : name_{name} {}

  std::string name_;
  std::vector<Rule<RuleMatch, Token>*> sub_rules_;
};

}  // namespace cuttlefish
