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
    const std::vector<std::string>& known_flags) {
  ArgumentLexer* tokenizer_raw_ptr = new ArgumentLexer(known_flags);
  std::unique_ptr<ArgumentLexer> tokenizer(tokenizer_raw_ptr);
  CF_EXPECT(tokenizer != nullptr);
  return std::move(tokenizer);
}

Result<std::vector<ArgToken>> ArgumentLexer::Tokenize(
    const std::vector<std::string>& inputs) const {
  std::vector<ArgToken> tokenized_items;
  for (const auto& input : inputs) {
    tokenized_items.emplace_back(CF_EXPECT(ProcessToken(input)));
  }
  return tokenized_items;
}

Result<std::vector<ArgToken>> ArgumentLexer::Tokenize(
    const CvdProtobufArg& inputs) const {
  std::vector<std::string> converted_inputs;
  converted_inputs.reserve(inputs.size());
  for (const auto& input : inputs) {
    converted_inputs.emplace_back(input);
  }
  auto tokenized = CF_EXPECT(Tokenize(converted_inputs));
  return tokenized;
}

Result<std::vector<ArgToken>> ArgumentLexer::Tokenize(
    const std::string& inputs, const std::string delim) const {
  auto inputs_in_vector = android::base::Tokenize(inputs, delim);
  auto tokenized = CF_EXPECT(Tokenize(inputs_in_vector));
  return tokenized;
}

Result<ArgToken> ArgumentLexer::ProcessToken(const std::string& token) const {
  // TODO(kwstephenkim): implement this method
  return ArgToken{ArgType::kError, token};
}

}  // namespace selector
}  // namespace cuttlefish
