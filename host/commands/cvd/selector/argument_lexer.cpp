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

namespace cuttlefish {
namespace selector {

Result<std::unique_ptr<ArgumentLexer>> ArgumentLexer::CreateTokenizer(
    const std::vector<std::string>& ordered_token_list) {
  ArgumentLexer* tokenizer_raw_ptr = new ArgumentLexer(ordered_token_list);
  std::unique_ptr<ArgumentLexer> tokenizer(tokenizer_raw_ptr);
  CF_EXPECT(tokenizer != nullptr);
  CF_EXPECT(tokenizer->Tokenize());
  return std::move(tokenizer);
}

Result<std::unique_ptr<ArgumentLexer>> ArgumentLexer::CreateTokenizer(
    const google::protobuf::RepeatedPtrField<std::string>& ordered_token_list) {
  std::vector<std::string> ordered_token_vector;
  ordered_token_vector.reserve(ordered_token_list.size());
  for (const auto& token : ordered_token_list) {
    ordered_token_vector.emplace_back(token);
  }
  std::unique_ptr<ArgumentLexer> tokenizer = std::move(
      CF_EXPECT(ArgumentLexer::CreateTokenizer(ordered_token_vector)));
  return std::move(tokenizer);
}

Result<std::unique_ptr<ArgumentLexer>> ArgumentLexer::CreateTokenizer(
    const std::string& ordered_token_list, const std::string& delimiter) {
  auto ordered_token_vector =
      android::base::Tokenize(ordered_token_list, delimiter);
  std::unique_ptr<ArgumentLexer> tokenizer = std::move(
      CF_EXPECT(ArgumentLexer::CreateTokenizer(ordered_token_vector)));
  return std::move(tokenizer);
}

Result<void> ArgumentLexer::Tokenize() {
  if (!tokenized_items_.empty()) {
    return {};
  }
  for (const auto& input : inputs_) {
    tokenized_items_.emplace_back(CF_EXPECT(Tokenize(input)));
  }
  return {};
}

Result<ArgToken> ArgumentLexer::Tokenize(const std::string& token) const {
  // TODO(kwstephenkim): implement Lexing
  return ArgToken(ArgType::kError, token);
}

}  // namespace selector
}  // namespace cuttlefish
