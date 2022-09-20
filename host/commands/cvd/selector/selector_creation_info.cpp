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

#include "host/commands/cvd/selector/selector_creation_info.h"

namespace cuttlefish {
namespace selector {
namespace {}  // namespace

CreationAnalyzer::CreationAnalyzer(
    const std::vector<std::string>& args,
    const std::unordered_map<std::string, std::string>& envs,
    const std::string<std::string>& selector_args)
    : args_(args),
      envs_(envs),
      selector_args_(selector_args),
      selector_options_parser_(selector_args) {}

Result<SelectorGroupCreationReport> Analyze() {
  CF_EXPECT(selector_options_parser_.Parse());
}

}  // namespace selector
}  // namespace cuttlefish
