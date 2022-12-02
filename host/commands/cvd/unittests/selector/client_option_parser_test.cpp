//
// Copyright (C) 2022 The Android Open Source Project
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

#include <gtest/gtest.h>

#include "host/commands/cvd/selector/argument_lexer.h"
#include "host/commands/cvd/unittests/selector/client_option_parser_helper.h"

namespace cuttlefish {
namespace selector {

TEST_P(ValidLexingTest, SuccessfulLexingTest) {
  auto lexer_gen_result = ArgumentLexerBuilder()(known_flags_);
  std::unique_ptr<ArgumentLexer> lexer =
      lexer_gen_result.ok() ? std::move(*lexer_gen_result) : nullptr;
  if (!lexer) {
    GTEST_SKIP() << "Memory allocation failed but it is not in the test scope.";
  }
  auto tokenized_result = lexer->Tokenize(lex_input_);

  ASSERT_TRUE(tokenized_result.ok()) << tokenized_result.error().Trace();
  ASSERT_EQ(*tokenized_result, expected_tokens_);
}

static LexerFlagsSpecification empty_known_flags;

INSTANTIATE_TEST_SUITE_P(
    ClientSpecificOptionParser, ValidLexingTest,
    testing::Values(LexerInputOutput{.known_flags_ = empty_known_flags,
                                     .lex_input_ = "",
                                     .expected_tokens_ = Tokens{}},
                    LexerInputOutput{
                        .known_flags_ = empty_known_flags,
                        .lex_input_ = "--device_name=hello-world,hello-yumi",
                        .expected_tokens_ = Tokens{
                            ArgToken{ArgType::kUnknownFlag, "--device_name"},
                            ArgToken{ArgType::kPositional,
                                     "hello-world,hello-yumi"}}}));

}  // namespace selector
}  // namespace cuttlefish
