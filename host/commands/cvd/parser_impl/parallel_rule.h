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
 * P is either "T" or "T" followed by P. For the sake of parser generator
 * algorithm/its simplicity, we enforce "T" P to be another "SequenceRule",
 * S. So the grammar will be:
 *
 * P:
 *   "T"
 *   S
 *
 * S:
 *   "T" P
 *
 * P is either "T" or S. And, that's a "parallel" rule.
 */
template <typename RuleMatch, typename Token>
class ParallelRule : public Rule<RuleMatch, Token> {
 public:
  using RuleMatchTreeNodePtr =
      std::unique_ptr<RuleMatchTreeNode<RuleMatch, Token>>;
  ~ParallelRule() override {}
  std::string Name() const override { return name_; }
  Result<RuleMatchTreeNodePtr> AnalyzeSyntax(
      std::deque<Token>& input_tokens) override {
    // create an output root AST node
    RuleMatchTreeNode<RuleMatch, Token>* new_sub_tree_root_raw =
        new RuleMatchTreeNode<RuleMatch, Token>(this, {});
    RuleMatchTreeNodePtr new_sub_tree_root(new_sub_tree_root_raw);
    CF_EXPECT(new_sub_tree_root != nullptr,
              "Failed to allocate memory for RuleMatchTreeNode");

    RuleMatchTreeNodePtr sub_ast_node;
    std::deque<Token> leftover;
    std::vector<std::string> ambiguous_rule_names;
    for (auto* sub_rule : sub_rules_) {
      std::deque copied(input_tokens);
      auto sub_ast_node_result = sub_rule->AnalyzeSyntax(copied);
      if (!sub_ast_node_result.ok()) {
        continue;
      }
      if (sub_ast_node) {
        if (allows_ambiguity_) {
          ambiguous_rule_names.push_back(sub_rule->Name());
          continue;
        } else {
          std::stringstream error_msg;
          error_msg << "ParallelRule \"" << name_ << "\" does not "
                    << " allow multiple sub rules to match." << std::endl
                    << "but these are match the input: "
                    << sub_ast_node->GetRule()->Name() << " and "
                    << (*sub_ast_node_result)->GetRule()->Name();
          return CF_ERR(error_msg.str());
        }
      }
      sub_ast_node = std::move(*sub_ast_node_result);
      leftover = std::move(copied);
      ambiguous_rule_names.push_back(sub_ast_node->GetRule()->Name());
    }
    if (!sub_ast_node) {
      return CF_ERR("No match was found for " + name_);
    }
    if (ambiguous_rule_names.size() > 1) {
      std::stringstream error_msg_stream;
      error_msg_stream << "The following symbolss are matched, among which we "
                       << "take " << sub_ast_node->GetRule()->Name() << " :"
                       << std::endl;
      for (const auto& rule_name : ambiguous_rule_names) {
        error_msg_stream << rule_name << std::endl;
      }
      auto error_msg = error_msg_stream.str();
      if (!error_msg.empty()) {
        error_msg.pop_back();
      }
      LOG(ERROR) << error_msg;
    }
    input_tokens = std::move(leftover);
    new_sub_tree_root->GetChildren().push_back(std::move(sub_ast_node));
    return new_sub_tree_root;
  }

  static Result<std::unique_ptr<ParallelRule>> Create(
      const std::string& name, const bool allows_ambiguity,
      const std::vector<Rule<RuleMatch, Token>*>& rules) {
    ParallelRule* new_parallel_rule_raw =
        new ParallelRule(name, allows_ambiguity, rules);
    auto new_parallel_rule =
        std::unique_ptr<ParallelRule>(new_parallel_rule_raw);
    CF_EXPECT(new_parallel_rule != nullptr,
              "Memory allocation failed for ParallelRule");
    for (const auto* rule : rules) {
      CF_EXPECT(
          name != rule->Name(),
          "Parallel rules cannot be recursive. S := S doesn't make sense.");
      CF_EXPECT(
          rule != new_parallel_rule.get(),
          "Parallel rules cannot be recursive. S := S doesn't make sense.");
    }
    return new_parallel_rule;
  }

  static Result<std::unique_ptr<ParallelRule>> Create(
      const std::string& name, const bool allows_ambiguity) {
    std::vector<Rule<RuleMatch, Token>*> rules;
    return CF_EXPECT(Create(name, allows_ambiguity, rules));
  }

  ParallelRule& AddRules(Rule<RuleMatch, Token> const* rule) {
    sub_rules_.push_back(rule);
    return *this;
  }

  ParallelRule& AddRules(const std::vector<Rule<RuleMatch, Token>*>& rules) {
    sub_rules_.insert(sub_rules_.end(), rules.cbegin(), rules.cend());
    return *this;
  }

 private:
  ParallelRule(const std::string& name, const bool allows_ambiguity,
               const std::vector<Rule<RuleMatch, Token>*>& rules)
      : name_{name}, allows_ambiguity_(allows_ambiguity), sub_rules_{rules} {}
  ParallelRule(const std::string& name, const bool allows_ambiguity)
      : name_{name}, allows_ambiguity_(allows_ambiguity) {}

  std::string name_;
  const bool allows_ambiguity_;
  std::vector<Rule<RuleMatch, Token>*> sub_rules_;
};

}  // namespace cuttlefish
