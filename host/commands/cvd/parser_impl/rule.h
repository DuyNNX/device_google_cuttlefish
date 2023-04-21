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
#include <optional>
#include <string>
#include <vector>

#include "common/libs/utils/result.h"
#include "host/commands/cvd/common_utils.h"

namespace cuttlefish {

template <typename RuleMatch, typename Token>
class Rule;

template <typename RuleMatch, typename Token>
class RuleMatchTreeNode {
 public:
  RuleMatchTreeNode(Rule<RuleMatch, Token>* rule,
                    std::vector<std::unique_ptr<RuleMatchTreeNode>> child_nodes)
      : rule_(rule), child_nodes_(std::move(child_nodes)) {}
  RuleMatchTreeNode(Rule<RuleMatch, Token>* rule,
                    std::vector<std::unique_ptr<RuleMatchTreeNode>> child_nodes,
                    const RuleMatch& matched_value)
      : rule_(rule),
        child_nodes_(std::move(child_nodes)),
        matched_value_(matched_value) {}
  const Rule<RuleMatch, Token>* GetRule() const { return rule_; }
  Rule<RuleMatch, Token>* GetRule() { return rule_; }
  const std::vector<std::unique_ptr<RuleMatchTreeNode>>& GetChildren() const {
    return child_nodes_;
  }
  std::vector<std::unique_ptr<RuleMatchTreeNode>>& GetChildren() {
    return child_nodes_;
  }
  const auto& GetMatchedValue() const { return matched_value_; }

  /* Returns "flattened" list of matched value
   *
   * Leaf must have a value. Non-leaf's value is ignored.
   *
   */
  Result<std::vector<RuleMatch>> GetMatchedValueRecursive() const {
    std::vector<RuleMatch> values;
    if (child_nodes_.empty()) {
      CF_EXPECT(matched_value_ != std::nullopt,
                "Leaf RuleMatchTreeNode must have a value.");
      values.push_back(*matched_value_);
      return values;
    }
    for (const auto& child : child_nodes_) {
      auto child_values = CF_EXPECT(child->GetMatchedValueRecursive());
      values.insert(values.end(), child_values.begin(), child_values.end());
    }
    return values;
  }

  std::string Name() const {
    std::string name;
    for (const auto& child : child_nodes_) {
      name.append(child->GetRule()->Name()).append(" ");
    }
    if (!name.empty()) {
      name.pop_back();
    }
    return name;
  }

 private:
  Rule<RuleMatch, Token>* rule_;
  std::vector<std::unique_ptr<RuleMatchTreeNode>> child_nodes_;
  std::optional<RuleMatch> matched_value_;
};

template <typename RuleMatch, typename Token>
class Rule {
 public:
  using RuleMatchTreeNodePtr =
      std::unique_ptr<RuleMatchTreeNode<RuleMatch, Token>>;
  virtual ~Rule() = 0;
  virtual std::string Name() const = 0;
  /**
   * Returns a node of abstract syntax tree, and consumes the input tokens
   *
   */
  virtual Result<RuleMatchTreeNodePtr> AnalyzeSyntax(
      std::deque<Token>& input_tokens) = 0;
};

template <typename RuleMatch, typename Token>
Rule<RuleMatch, Token>::~Rule() {}

}  // namespace cuttlefish
