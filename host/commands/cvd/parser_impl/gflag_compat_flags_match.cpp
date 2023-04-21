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

#include "host/commands/cvd/parser_impl/gflag_compat_flags_match.h"

#include <algorithm>
#include <map>

#include "common/libs/utils/contains.h"
#include "host/commands/cvd/parser_impl/vector_print.h"

namespace cuttlefish {

GflagMatchRule::GflagMatchRule(const std::string& name,
                               const std::vector<Flag>& flags)
    : name_{name}, original_flags_in_order_(flags) {}

GflagMatchRule::~GflagMatchRule() {}

Result<std::unique_ptr<GflagMatchRule>> GflagMatchRule::Create(
    const std::string& name, const std::vector<Flag>& flags) {
  for (const auto& flag : flags) {
    CF_EXPECT(!IsInvalidFlagGuard(flag) && !IsUnexpectedArgumentGuard(flag));
    const auto& aliases = flag.Aliases();
    for (const auto& alias : aliases) {
      CF_EXPECT(alias.mode != FlagAliasMode::kFlagConsumesArbitrary,
                "kFlagConsumesArbitrary is not supported");
    }
  }
  GflagMatchRule* new_match_rule_raw = new GflagMatchRule(name, flags);
  std::unique_ptr<GflagMatchRule> new_match_rule =
      std::unique_ptr<GflagMatchRule>(new_match_rule_raw);
  CF_EXPECT(new_match_rule != nullptr,
            "Memory allocation failed for GflagMatchRule");
  return new_match_rule;
}

Result<std::unique_ptr<GflagMatchRule>> GflagMatchRule::Create(
    const std::string& name, const Flag& flag) {
  std::vector<Flag> flags{flag};
  return CF_EXPECT(Create(name, flags));
}

std::string GflagMatchRule::Name() const { return name_; }

static Result<std::map<int, std::vector<Flag*>>> TokenCountToFlagMap(
    std::vector<Flag>& flags) {
  std::map<int, std::vector<Flag*>> token_count_flag_map;
  for (auto& flag : flags) {
    for (const auto& alias : flag.Aliases()) {
      const auto mode = alias.mode;
      int n_tokens = 0;
      if (mode == FlagAliasMode::kFlagPrefix ||
          mode == FlagAliasMode::kFlagExact) {
        n_tokens = 1;
      } else if (mode == FlagAliasMode::kFlagConsumesFollowing) {
        n_tokens = 2;
      } else {
        return CF_ERR("Unsupported FlagAliasMode");
      }
      if (!Contains(token_count_flag_map, n_tokens)) {
        token_count_flag_map[n_tokens] = std::vector<Flag*>{};
      }
      Flag* flag_ptr = std::addressof(flag);
      if (!Contains(token_count_flag_map.at(n_tokens), flag_ptr)) {
        token_count_flag_map[n_tokens].push_back(flag_ptr);
      }
    }
  }
  return token_count_flag_map;
}

Result<cvd_common::Args> GflagMatchRule::MatchAsMuchAsPossible(
    std::vector<std::string>& input_tokens,
    const std::map<int, std::vector<Flag*>>& token_count_flag_map) {
  if (input_tokens.empty() || token_count_flag_map.empty()) {
    return {};
  }
  cvd_common::Args matched_sequences;

  std::vector<int> possible_n_tokens;
  possible_n_tokens.reserve(token_count_flag_map.size());
  for (const auto& [n_token, _] : token_count_flag_map) {
    possible_n_tokens.push_back(n_token);
  }

  std::sort(possible_n_tokens.begin(), possible_n_tokens.end());

  for (const int n_token : possible_n_tokens) {
    if (input_tokens.size() < n_token) {
      continue;
    }
    std::vector<std::string> first_n_tokens{input_tokens.cbegin(),
                                            input_tokens.cbegin() + n_token};
    const auto& flag_pointers = token_count_flag_map.at(n_token);
    for (const auto* flag_pointer : flag_pointers) {
      if (!flag_pointer->Parse(first_n_tokens) || !first_n_tokens.empty()) {
        continue;
      }

      matched_sequences.insert(matched_sequences.end(), input_tokens.cbegin(),
                               input_tokens.cbegin() + n_token);
      input_tokens.erase(input_tokens.begin(), input_tokens.begin() + n_token);
      auto recursive_call_match_sequence =
          CF_EXPECT(MatchAsMuchAsPossible(input_tokens, token_count_flag_map));
      matched_sequences.insert(matched_sequences.end(),
                               recursive_call_match_sequence.begin(),
                               recursive_call_match_sequence.end());
      return matched_sequences;
    }
  }

  CF_EXPECT(matched_sequences.empty());
  return matched_sequences;
}

Result<GflagMatchRule::RuleMatchTreeNodePtr> GflagMatchRule::AnalyzeSyntax(
    std::deque<std::string>& input_tokens) {
  std::vector<Flag> flags_in_order(original_flags_in_order_);
  std::function<bool(const FlagMatch&)> nop_setter(
      [](const FlagMatch&) { return true; });
  for (auto& flag : flags_in_order) {
    flag.Setter(nop_setter);
  }
  // # of tokens to be consume --> pointer of each flag
  auto token_count_flag_map = CF_EXPECT(TokenCountToFlagMap(flags_in_order));
  std::vector<std::string> copied_inputs(input_tokens.begin(),
                                         input_tokens.end());
  auto matched =
      CF_EXPECT(MatchAsMuchAsPossible(copied_inputs, token_count_flag_map));
  const size_t num_tokens_to_delete = matched.size();
  RuleMatchTreeNode<cvd_common::Args, std::string>* match_tree_node =
      new RuleMatchTreeNode<cvd_common::Args, std::string>(
          {this, {}, std::move(matched)});
  auto output =
      std::unique_ptr<RuleMatchTreeNode<cvd_common::Args, std::string>>(
          match_tree_node);
  for (size_t i = 0; i != num_tokens_to_delete; i++) {
    input_tokens.pop_front();
  }
  return output;
}

}  // namespace cuttlefish
