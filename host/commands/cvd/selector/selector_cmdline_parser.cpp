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

#include "host/commands/cvd/selector/selector_cmdline_parser.h"

#include <algorithm>
#include <cctype>
#include <deque>
#include <stack>

namespace cuttlefish {
namespace selector {
namespace {

std::vector<std::string> Phase1(const std::vector<std::string>& args) {
  std::vector<std::string> phase1_processed;
  for (const auto& arg : args) {
    if (arg.empty() || arg.front() != '[' || arg.size() == 1) {
      phase1_processed.emplace_back(arg);
      continue;
    }
    phase1_processed.emplace_back("[");
    phase1_processed.emplace_back(arg.substr(1));
  }
  return phase1_processed;
}

std::deque<std::string> Phase2(std::vector<std::string>& phase1_processed) {
  std::deque<std::string> phase2_processed;
  for (auto& phase1_arg : phase1_processed) {
    if (phase1_arg.empty() || phase1_arg.back() != ']' ||
        phase1_arg.size() == 1) {
      phase2_processed.emplace_back(std::move(phase1_arg));
      continue;
    }
    phase2_processed.emplace_back(phase1_arg.substr(0, phase1_arg.size() - 1));
    phase2_processed.emplace_back("]");
  }
  return phase2_processed;
}

bool HasSelectorOption(const std::deque<std::string>& phase2_processed) {
  return std::find(phase2_processed.cbegin(), phase2_processed.cend(), "[") !=
         phase2_processed.end();
}

}  // namespace

bool IsSubcmdString(const std::string& subcmd) {
  if (subcmd.empty()) return false;
  int first_char = *subcmd.cbegin();
  if (!std::isalpha(first_char) && first_char != '_' &&
      !std::isdigit(first_char)) {
    return false;
  }
  for (auto itr = subcmd.cbegin() + 1; itr != subcmd.cend(); itr++) {
    auto c = *itr;
    if (std::isalpha(first_char) || std::isdigit(first_char) || c == '-' ||
        c == '_')
      continue;
    return false;
  }
  return true;
}

Result<SeparatedArguments> Parse(const std::vector<std::string>& args) {
  // Phases 1:
  //  separate '[' as an independent token. e.g. "[-h"--> {"[", "-h"}
  auto phase1_processed = Phase1(args);

  // Phases 2:
  //  separate ']' as an independent token. e.g. "--n=f]" --> {"--n=f", "]"}
  std::deque<std::string> phase2_processed = Phase2(phase1_processed);

  // check if there is no selector option at all
  if (!HasSelectorOption(phase2_processed)) {
    SeparatedArguments result;
    result.args.insert(result.args.end(), phase2_processed.begin(),
                       phase2_processed.end());
    return {result};
  }

  // Phase 3
  //  Verify the order:
  //  optional program_name, [ selector options ], subcmd, subcmd args
  //
  //  Note that nested [] inside selector options are not allowed.
  //  The very first [*] is the selector option follwed by subcmd
  SeparatedArguments result;
  std::vector<std::string>& phase3_processed = result.selector_specific_args;
  std::optional<std::string> prog_path;
  if (!phase2_processed.empty() && phase2_processed.front() != "[") {
    prog_path = phase2_processed.front();
    phase2_processed.pop_front();
  }
  CF_EXPECT(phase2_processed.front() == "[");

  int n_brackets_in_stack = 0;
  while (!phase2_processed.empty()) {
    auto phase2_arg = phase2_processed.front();
    phase2_processed.pop_front();
    if (phase2_arg == "[") {
      n_brackets_in_stack++;
      continue;
    }
    if (phase2_arg == "]") {
      CF_EXPECT(n_brackets_in_stack == 1);
      n_brackets_in_stack--;
      break;
    }
    phase3_processed.emplace_back(phase2_arg);
  }
  // no subcmd but selector options were given, so this is an error
  CF_EXPECT(!phase2_processed.empty());

  // as non-selector arguments are not empty, and the selector
  // arguments are not empty, there should be subcommand
  CF_EXPECT(IsSubcmdString(phase2_processed.front()));

  if (prog_path) {
    result.args.emplace_back(*prog_path);
  }
  result.args.insert(std::end(result.args),
                     std::make_move_iterator(phase2_processed.begin()),
                     std::make_move_iterator(phase2_processed.end()));
  return {result};
}

}  // namespace selector
}  // namespace cuttlefish
