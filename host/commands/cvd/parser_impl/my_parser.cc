//
// Copyright (C) 2023 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <android-base/strings.h>

#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/result.h"
#include "host/commands/cvd/parser_impl/exact_match.h"
#include "host/commands/cvd/parser_impl/gflag_compat_flags_match.h"
#include "host/commands/cvd/parser_impl/parallel_rule.h"
#include "host/commands/cvd/parser_impl/rule.h"
#include "host/commands/cvd/parser_impl/sequence_rule.h"
#include "host/commands/cvd/parser_impl/vector_print.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

Result<void> TestingExactMatch(std::vector<std::string> args) {
  std::unique_ptr<Rule<cvd_common::Args, std::string>> rule =
      CF_EXPECT(ExactMatchRule::Create("XorYorZ", {"x", "y", "z"}));
  CF_EXPECT(rule != nullptr);
  while (!args.empty()) {
    std::deque<std::string> copy{args.begin(), args.end()};
    auto syntax_analysis_result = rule->AnalyzeSyntax(copy);
    if (!syntax_analysis_result.ok()) {
      LOG(ERROR) << args << " was "
                 << "not matched" << std::endl;
      continue;
    }
    args = std::vector<std::string>{copy.begin(), copy.end()};
    auto rule_match_node = std::move(*syntax_analysis_result);
    CF_EXPECT(rule_match_node->GetRule() == rule.get(),
              "Rule parser did not return its own address");
    CF_EXPECT(rule_match_node->GetChildren().empty(),
              "Terminal Rule parser should return a leaf AST node");
    CF_EXPECT(rule_match_node->GetMatchedValue() != std::nullopt,
              "Value must not be nullopt");
    LOG(ERROR) << rule_match_node->GetMatchedValue().value() << std::endl;
  }
  return {};
}

Result<void> TestingFlagParser() {
  std::vector<std::string> cmd_args = android::base::Tokenize(
      "--help --image_path /my/home/dir --daemon=false -h --noverbose nothing "
      "--invalid",
      " ");
  std::vector<std::string> expected = android::base::Tokenize(
      "--help --image_path /my/home/dir --daemon=false -h --noverbose", " ");
  LOG(ERROR) << __FUNCTION__ << " :" << std::endl;
  LOG(ERROR) << "  cmd args : " << cmd_args << std::endl;

  bool help = false;
  std::string image_path;
  bool daemon = true;
  bool verbose = false;
  Flag help_flag =
      GflagsCompatFlag("help", help).Alias({FlagAliasMode::kFlagExact, "-h"});
  Flag image_path_flag = GflagsCompatFlag("image_path", image_path);
  Flag daemon_flag = GflagsCompatFlag("daemon", daemon);
  Flag verbose_flag = GflagsCompatFlag("verbose", verbose);
  std::vector<Flag> flags{help_flag, image_path_flag, daemon_flag,
                          verbose_flag};
  auto gflag_matcher = CF_EXPECT(GflagMatchRule::Create("GflagList", flags));
  std::deque<std::string> cmd_args_queue{cmd_args.begin(), cmd_args.end()};
  auto rule_match_node =
      CF_EXPECT(gflag_matcher->AnalyzeSyntax(cmd_args_queue));
  CF_EXPECT(rule_match_node->GetRule() == gflag_matcher.get(),
            "Rule parser did not return its own address");
  CF_EXPECT(rule_match_node->GetChildren().empty(),
            "Terminal Rule parser should return a leaf AST node");
  CF_EXPECT(rule_match_node->GetMatchedValue() != std::nullopt,
            "Value must not be nullopt");

  const auto& matched_cmd_args = rule_match_node->GetMatchedValue().value();
  LOG(ERROR) << "matched: " << matched_cmd_args << std::endl;
  return {};
}

Result<void> TestingSequence() {
  std::deque<std::string> inputs{"x", "y", "x", "A"};
  std::unique_ptr<Rule<cvd_common::Args, std::string>> x_or_y_or_z_rule =
      CF_EXPECT(ExactMatchRule::Create("XorYorZ", {"x", "y", "z"}));

  using CvdSequenceRule = SequenceRule<cvd_common::Args, std::string>;
  auto three_xyz_rule = CF_EXPECT(CvdSequenceRule::Create("ThreeXYZs"));
  three_xyz_rule->AppendRules(
      {x_or_y_or_z_rule.get(), x_or_y_or_z_rule.get(), x_or_y_or_z_rule.get()});
  auto rule_match_node = CF_EXPECT(three_xyz_rule->AnalyzeSyntax(inputs));
  const auto& matched_subrules = rule_match_node->GetChildren();
  for (const auto& child_match : matched_subrules) {
    LOG(ERROR) << child_match->GetRule()->Name() << " : "
               << child_match->GetMatchedValue() << std::endl;
  }
  LOG(ERROR) << "Leftover inputs : " << inputs << std::endl;
  return {};
}

/**
 *
 * G:
 *    two of [xyz]
 *    R
 *    List of Flags
 *
 * where R is,
 *  R := (two of [xyz]) R
 * (this is 2n [xy]s where n > 0)
 *
 */
Result<void> TestingParallel() {
  std::vector<std::deque<std::string>> inputs{
      //      {"x", "y"},
      //      {"-h", "--verbose=true", "--image_path", "/some/dir"},
      {"x", "y", "z", "x", "q"}};
  for (auto& input_tokens : inputs) {
    std::unique_ptr<Rule<cvd_common::Args, std::string>> x_or_y_or_z_rule =
        CF_EXPECT(ExactMatchRule::Create("XorYorZ", {"x", "y", "z"}));

    bool help = false;
    std::string image_path;
    bool verbose = false;
    Flag help_flag =
        GflagsCompatFlag("help", help).Alias({FlagAliasMode::kFlagExact, "-h"});
    Flag image_path_flag = GflagsCompatFlag("image_path", image_path);
    Flag verbose_flag = GflagsCompatFlag("verbose", verbose);
    std::vector<Flag> flags{help_flag, image_path_flag, verbose_flag};
    auto list_of_flags = CF_EXPECT(GflagMatchRule::Create("GflagList", flags));

    using CvdSequenceRule = SequenceRule<cvd_common::Args, std::string>;
    auto two_xyz_rule = CF_EXPECT(CvdSequenceRule::Create("TwoXYZs"));
    auto symbol_r = CF_EXPECT(CvdSequenceRule::Create("R"));
    using CvdParallelRule = ParallelRule<cvd_common::Args, std::string>;
    const bool allows_ambiguity = true;
    auto symbol_g = CF_EXPECT(CvdParallelRule::Create("G", allows_ambiguity));

    two_xyz_rule->AppendRules({x_or_y_or_z_rule.get(), x_or_y_or_z_rule.get()});
    symbol_r->AppendRules({two_xyz_rule.get(), symbol_r.get()});
    symbol_g->AddRules(
        {two_xyz_rule.get(), symbol_r.get(), list_of_flags.get()});

    auto rule_match_node = CF_EXPECT(symbol_g->AnalyzeSyntax(input_tokens));
    LOG(ERROR) << "Leftover input_tokens : " << input_tokens << std::endl;
  }
  return {};
}

Result<void> TestingR() {
  using CvdSequenceRule = SequenceRule<cvd_common::Args, std::string>;
  std::deque<std::string> input_tokens{"x", "y", "z", "x", "q"};
  std::unique_ptr<Rule<cvd_common::Args, std::string>> x_or_y_or_z_rule =
      CF_EXPECT(ExactMatchRule::Create("XorYorZ", {"x", "y", "z"}));
  auto two_xyz_rule = CF_EXPECT(CvdSequenceRule::Create("TwoXYZs"));
  auto symbol_r = CF_EXPECT(CvdSequenceRule::Create("R"));
  two_xyz_rule->AppendRules({x_or_y_or_z_rule.get(), x_or_y_or_z_rule.get()});
  symbol_r->AppendRules({two_xyz_rule.get(), symbol_r.get()});
  auto rule_match_node = CF_EXPECT(symbol_r->AnalyzeSyntax(input_tokens));
  LOG(ERROR) << "Leftover input_tokens : " << input_tokens << std::endl;
  return {};
}

Result<void> ParserMain(const std::vector<std::string>& args) {
  LOG(ERROR) << args << std::endl;
  /*

  LOG(ERROR) << "Testing Exact Match";
  CF_EXPECT(TestingExactMatch(args));

  LOG(ERROR) << "Testing FlagParser";
  CF_EXPECT(TestingFlagParser());

  LOG(ERROR) << "Testing Sequence";
  CF_EXPECT(TestingSequence());
  */
  LOG(ERROR) << "Testing R";
  CF_EXPECT(TestingR());
  LOG(ERROR) << "Testing Parallel";
  CF_EXPECT(TestingParallel());
  return {};
}

}  // namespace cuttlefish

static std::vector<std::string> ArgvToArgs(int argc, char* argv[]) {
  if (argc <= 0 || !argv) {
    return {};
  }
  std::vector<std::string> vec;
  vec.reserve(argc);
  for (int i = 0; i < argc && argv[i]; i++) {
    vec.push_back(argv[i]);
  }
  return vec;
}

int main(int argc, char* argv[]) {
  auto args = ArgvToArgs(argc - 1, argv + 1);
  auto result = cuttlefish::ParserMain(args);
  if (result.ok()) {
    return 0;
  }
  LOG(ERROR) << result.error().Trace() << std::endl;
  return 1;
}
