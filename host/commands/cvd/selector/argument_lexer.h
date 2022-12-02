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
#include <vector>

#include <cvd_server.pb.h>

#include "common/libs/utils/result.h"

namespace cuttlefish {
namespace selector {

// list of all known patterns
enum class ArgType : int { kKnownFlag, kUnknownFlag, kPositional, kError };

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

  auto GetType() const { return type_; }
  const auto& GetToken() const { return token_; }
  bool operator==(const ArgToken& dst) const {
    return GetType() == dst.GetType() && GetToken() == dst.GetToken();
  }

 private:
  ArgType type_;
  std::string token_;
};

class ArgumentLexer {
 public:
  static Result<std::unique_ptr<ArgumentLexer>> CreateTokenizer(
      const std::vector<std::string>& ordered_token_list);

  static Result<std::unique_ptr<ArgumentLexer>> CreateTokenizer(
      const google::protobuf::RepeatedPtrField<std::string>&
          ordered_token_list);

  static Result<std::unique_ptr<ArgumentLexer>> CreateTokenizer(
      const std::string& ordered_token_list,
      const std::string& delimiter = " ");

  const std::vector<ArgToken>& Tokens() const { return tokenized_items_; }

 private:
  ArgumentLexer(const std::vector<std::string>& container)
      : inputs_{container} {}

  Result<void> Tokenize();
  Result<ArgToken> Tokenize(const std::string& token) const;

  const std::vector<std::string> inputs_;
  std::vector<ArgToken> tokenized_items_;
};

}  // namespace selector
}  // namespace cuttlefish
