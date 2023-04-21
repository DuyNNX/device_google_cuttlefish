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
#include "host/commands/cvd/parser_impl/rule.h"
#include "host/commands/cvd/parser_impl/vector_print.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

Result<void> TestingExactMatch(std::vector<std::string> args) {
  std::unique_ptr<Rule<cvd_common::Args, std::string>> rule =
      CF_EXPECT(ExactMatchRule::Create("XorYorZ", {"x", "y", "z"}));
  CF_EXPECT(rule != nullptr);
  while (!args.empty()) {
    std::string arg = args.front();
    args.erase(args.begin());
    std::vector<std::string> v{arg};
    auto syntax_analysis_result = rule->AnalyzeSyntax(v);
    if (!syntax_analysis_result.ok()) {
      std::cout << arg << " was "
                << "not matched" << std::endl;
      continue;
    }
    std::cout << arg << " was "
              << "matched" << std::endl;
    auto rule_match_vector = std::move(*syntax_analysis_result);
    CF_EXPECT_EQ(rule_match_vector.size(), 1);
    CF_EXPECT(rule_match_vector.front().first == nullptr,
              "rule_match_vector.front().first is not null");
    std::cout << rule_match_vector.front().second << std::endl;
  }
  return {};
}

Result<void> TestingFlagParser() {
  std::vector<std::string> cmd_args = android::base::Tokenize(
      "--help --image_path /my/home/dir --daemon=false --noverbose nothing "
      "--invalid",
      " ");
  std::vector<std::string> expected = android::base::Tokenize(
      "--help --image_path /my/home/dir --daemon=false --noverbose", " ");
  std::cout << __FUNCTION__ << " :" << std::endl;
  std::cout << "  cmd args : " << cmd_args << std::endl;

  bool help = false;
  std::string image_path;
  bool daemon = true;
  bool verbose = false;
  Flag help_flag = GflagsCompatFlag("help", help);
  Flag image_path_flag = GflagsCompatFlag("image_path", image_path);
  Flag daemon_flag = GflagsCompatFlag("daemon", daemon);
  Flag verbose_flag = GflagsCompatFlag("verbose", verbose);
  std::vector<Flag> flags{help_flag, image_path_flag, daemon_flag,
                          verbose_flag};
  auto gflag_matcher = CF_EXPECT(GflagMatchRule::Create("GflagList", flags));
  auto rule_match_vector = CF_EXPECT(gflag_matcher->AnalyzeSyntax(cmd_args));
  CF_EXPECT_EQ(rule_match_vector.size(), 1);
  std::cout << rule_match_vector.front().second << std::endl;
  CF_EXPECT_EQ(expected, rule_match_vector.front().second);
  return {};
}

Result<void> ParserMain(const std::vector<std::string>& args) {
  std::cout << args << std::endl;
  CF_EXPECT(TestingExactMatch(args));

  CF_EXPECT(TestingFlagParser());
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
  auto args = ArgvToArgs(argc, argv);
  args[0] = "cvd";
  auto result = cuttlefish::ParserMain(args);
  if (result.ok()) {
    return 0;
  }
  std::cout << result.error().Trace() << std::endl;
  return 1;
}
