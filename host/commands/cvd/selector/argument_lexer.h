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

#pragma once

#include <memory>
#include <string>
#include <unordered_set>

#include <cvd_server.pb.h>

#include "common/libs/utils/result.h"

namespace cuttlefish {
namespace selector {

/**
 * A "token" is each piece of command line argument that is mostly
 * separated by " ". However, we know that "--instance_nums=5" is
 * allowed. That's two pieces: "--instance_num" and "5".
 *
 * Each token has a type. The type is a useful information for the
 * grammar parser, which will use this lexer.
 *
 * Before going into the details, we assume that a set of flags are
 * pre-registered, and the user may still give unregisterred flags.
 *
 * Note that the purpose of this lexer/parser is to separate cvd
 * client specific arguments and the "subcmd" from the rest. So,
 * "registered" arguments would be the cvd client specific arguments.
 * The unregisterred arguments would be for the sub tool.
 *
 * Also, in terms of lexing, boolean flags are treated differently
 * from others as they could be "--noflag_name."
 *
 * As an example, we register a boolean flag, "--foo". For now,
 * assume that there is no "--" in the argument list.
 *
 * 1. kKnownValueFlag
 *    --foo, -foo that takes non-boolean value
 * 2. kKnownBoolFlag
 *    --nodaemon, -daemon, etc, which may or may not take a boolean arg
 * 3. kUnknownFlag
 *    -anything_else or --anything_else
 * 4. kPositional
 *    mostly without leading "-" or "--"
 * 5. kDoubleDash
 *    "--"
 * 6. kError
 *    The rest.
 *
 * Note that everything after the first "--" is regarded as a positional
 * argument.
 *
 *  e.g. --foo in "cvd --foo start" is a flag
 *       --foo in "cvd -- --foo start" is a positional argument as it is
 *       after "--"
 */
enum class ArgType : int {
  kKnownValueFlag,
  kKnownBoolFlag,
  kUnknownFlag,
  kPositional,
  kDoubleDash,
  kError
};

class ArgToken {
 public:
  ArgToken() = delete;
  ArgToken(const ArgType arg_type, const std::string& token)
      : type_(arg_type), token_(token) {}
  ArgToken(const ArgToken& src) = default;
  ArgToken(ArgToken&& src) = default;
  ArgToken& operator=(const ArgToken& src) {
    type_ = src.type_;
    token_ = src.token_;
    return *this;
  }
  ArgToken& operator=(ArgToken&& src) {
    type_ = std::move(src.type_);
    token_ = std::move(src.token_);
    return *this;
  }

  auto Type() const { return type_; }
  const auto& Token() const { return token_; }
  bool operator==(const ArgToken& dst) const {
    return Type() == dst.Type() && Token() == dst.Token();
  }

 private:
  ArgType type_;
  std::string token_;
};

class ArgumentLexer {
  friend class ArgumentLexerBuilder;
  using CvdProtobufArg = google::protobuf::RepeatedPtrField<std::string>;

 public:
  Result<std::vector<ArgToken>> Tokenize(const std::vector<std::string>& args);
  Result<std::vector<ArgToken>> Tokenize(const CvdProtobufArg& args);
  Result<std::vector<ArgToken>> Tokenize(const std::string& args,
                                         const std::string delim = " ");

 private:
  // Lexer factory function will internally generate this,
  // and give it to ArgumentLexer.
  struct FlagPatterns {
    /* represents flags that takes values
     * e.g. -device_name, --device_name (which would take an additional
     * positional arg.
     *
     * With the given example, this set shall be:
     *  {"-device_name", "--device_name"}
     */
    std::unordered_set<std::string> value_patterns;
    /* boolean flags
     * e.g. --daemon, --nodaemon
     *
     * With the given example, this set shall be:
     *  {"-daemon", "--daemon", "-nodaemon", "--nodaemon"}
     */
    std::unordered_set<std::string> bool_patterns;
  };
  ArgumentLexer(FlagPatterns&& flag_patterns)
      : flag_patterns_{std::move(flag_patterns)} {}

  // cut --device_name=x,y,z into --device_name x,y,z, and so on
  // --device_name=x,y,z, consists of two tokens
  // leading = follwed by other letters is regarded as a positional argument
  Result<std::vector<std::string>> Preprocess(
      const std::vector<std::string>& args);
  ArgToken Process(const std::string& token) const;
  FlagPatterns flag_patterns_;
};

// input to the lexer factory function
struct LexerFlagsSpecification {
  std::unordered_set<std::string> known_boolean_flags;
  std::unordered_set<std::string> known_value_flags;
};

/*
 * At the top level, there are only two tokens: flag and positional tokens.
 *
 * A flag token starts with "-" or "--" followed by one or more non "-" letters.
 * A positional token starts with any character other than "-".
 *
 * Between flag tokens, there are "known" and "unknown" flag tokens.
 *
 */
class ArgumentLexerBuilder {
  using FlagPatterns = ArgumentLexer::FlagPatterns;

 public:
  Result<std::unique_ptr<ArgumentLexer>> operator()(
      const LexerFlagsSpecification& known_flags);

 private:
  Result<FlagPatterns> GenerateFlagPatterns(
      const LexerFlagsSpecification& known_flags);
};

}  // namespace selector
}  // namespace cuttlefish
