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

#include "host/commands/cvd/selector/argument_lexer.h"

#include <android-base/strings.h>

#include <regex>
#include <vector>

#include "host/commands/cvd/selector/instance_database_utils.h"

namespace cuttlefish {
namespace selector {
namespace {

template <typename... Sets>
bool Included(const std::string& item, Sets&&... containers) {
  return ((Contains(std::forward<Sets>(containers), item)) || ... || false);
}

}  // namespace

/*
 * Eventually, we get two sets, each include strings start with "-" or "--".
 *
 * Say, the two sets are BaseSet and NoPrependedSet.
 *
 * Given a boolean flag --foo, these will happen:
 *   BaseSet = BaseSet U {"--foo", "-foo"}
 *   NoPrependedSet = NoPrependedSet U  {"--nofoo", "-nofoo"}
 * Given a non boolean flag --bar, these will happen:
 *   BaseSet = BaseSet U {"--bar", "-bar"}
 *
 * Later on, when the parser reads a token, the parser will look up the
 * two sets to see if the token that is supposedly a flag is a known
 * flag.
 */
Result<ArgumentLexerBuilder::FlagPatterns>
ArgumentLexerBuilder::GenerateFlagPatterns(
    const LexerFlagsSpecification& known_flags) {
  FlagPatterns flag_patterns;
  auto duplicated = [&flag_patterns](const std::string& pattern) {
    return Included(pattern, flag_patterns.base_patterns,
                    flag_patterns.no_prepended_patterns);
  };
  for (const auto& non_bool_flag : known_flags.known_value_flags) {
    const auto one_dash = "-" + non_bool_flag;
    const auto two_dashes = "--" + non_bool_flag;
    CF_EXPECT(!duplicated(one_dash));
    CF_EXPECT(!duplicated(two_dashes));
    flag_patterns.base_patterns.insert(one_dash);
    flag_patterns.base_patterns.insert(two_dashes);
  }
  for (const auto& bool_flag : known_flags.known_boolean_flags) {
    const auto one_dash = "-" + bool_flag;
    const auto two_dashes = "--" + bool_flag;
    const auto one_dash_with_no = "-no" + bool_flag;
    const auto two_dashes_with_no = "--no" + bool_flag;
    CF_EXPECT(!duplicated(one_dash));
    CF_EXPECT(!duplicated(two_dashes));
    CF_EXPECT(!duplicated(one_dash_with_no));
    CF_EXPECT(!duplicated(two_dashes_with_no));
    flag_patterns.base_patterns.insert(one_dash);
    flag_patterns.base_patterns.insert(two_dashes);
    flag_patterns.no_prepended_patterns.insert(one_dash_with_no);
    flag_patterns.no_prepended_patterns.insert(two_dashes_with_no);
  }
  return flag_patterns;
}

Result<std::unique_ptr<ArgumentLexer>> ArgumentLexerBuilder::operator()(
    const LexerFlagsSpecification& known_flags) {
  auto flag_patterns = CF_EXPECT(GenerateFlagPatterns(known_flags));
  ArgumentLexer* new_lexer = new ArgumentLexer(std::move(flag_patterns));
  CF_EXPECT(new_lexer != nullptr,
            "Memory allocation for ArgumentLexer failed.");
  return std::unique_ptr<ArgumentLexer>{new_lexer};
}

ArgToken ArgumentLexer::Process(const std::string& token) const {
  if (token == "--") {
    return ArgToken{ArgType::kDoubleDash, token};
  }
  std::regex flag_pattern("[\\-][\\-]?[^\\-]+.*");
  std::regex base_pattern("[^\\-]+.*");
  if (std::regex_match(token, base_pattern)) {
    return ArgToken{ArgType::kPositional, token};
  }
  if (!std::regex_match(token, flag_pattern)) {
    return ArgToken{ArgType::kError, token};
  }
  if (Contains(flag_patterns_.base_patterns, token)) {
    return ArgToken{ArgType::kKnownBaseFlag, token};
  }
  if (Contains(flag_patterns_.no_prepended_patterns, token)) {
    return ArgToken{ArgType::kKnownNoPrependedFlag, token};
  }
  return ArgToken{ArgType::kUnknownFlag, token};
}

Result<std::vector<ArgToken>> ArgumentLexer::Tokenize(
    const CvdProtobufArg& args) {
  std::vector<std::string> args_vec;
  args_vec.reserve(args.size());
  for (const auto& arg : args) {
    args_vec.emplace_back(arg);
  }
  auto arg_tokens = CF_EXPECT(Tokenize(args_vec));
  return arg_tokens;
}

Result<std::vector<ArgToken>> ArgumentLexer::Tokenize(const std::string& args,
                                                      const std::string delim) {
  auto args_vec = android::base::Tokenize(args, delim);
  auto arg_tokens = CF_EXPECT(Tokenize(args_vec));
  return arg_tokens;
}

Result<std::vector<ArgToken>> ArgumentLexer::Tokenize(
    const std::vector<std::string>& args) {
  std::vector<ArgToken> tokenized;
  auto intersection = Intersection(flag_patterns_.base_patterns,
                                   flag_patterns_.no_prepended_patterns);
  CF_EXPECT(intersection.empty());
  auto preprocessed_args = CF_EXPECT(Preprocess(args));
  bool double_dash_present = false;
  for (const auto& arg : preprocessed_args) {
    if (double_dash_present) {
      tokenized.emplace_back(ArgType::kPositional, arg);
      continue;
    }
    auto arg_token = Process(arg);
    if (arg_token.Type() == ArgType::kDoubleDash) {
      double_dash_present = true;
    }
    tokenized.emplace_back(arg_token);
  }
  return tokenized;
}

Result<std::vector<std::string>> ArgumentLexer::Preprocess(
    const std::vector<std::string>& args) {
  std::vector<std::string> new_args;
  std::regex pattern("[\\-][\\-]?[^\\-]+.*=.*");
  for (const auto& arg : args) {
    if (!std::regex_match(arg, pattern)) {
      new_args.emplace_back(arg);
      continue;
    }
    // needs to split based on the first '='
    // --something=another_thing or
    //  -something=another_thing
    auto equal_sign_pos = arg.find_first_of("=");
    auto first_token = arg.substr(0, equal_sign_pos);
    auto second_token = arg.substr(equal_sign_pos + 1);
    new_args.emplace_back(first_token);
    new_args.emplace_back(second_token);
  }
  return new_args;
}

}  // namespace selector
}  // namespace cuttlefish
