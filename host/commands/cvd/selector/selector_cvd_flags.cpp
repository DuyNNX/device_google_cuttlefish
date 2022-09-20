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

#include "host/commands/cvd/selector/selector_cvd_flags.h"

#include <regex>

#include <android-base/strings.h>

#include "host/commands/cvd/instance_database_utils.h"

namespace cuttlefish {
namespace selector {

SelectorOptionParser::SelectorOptionParser(const std::vector<std::string>& args)
    : parsed_(false), passed_(false), args_(args) {
  flags_.emplace_back(GflagsCompatFlag("name", name_));
}

Result<void> SelectorOptionParser::Parse() {
  if (parsed_) {
    CF_EXPECT(passed_ == true);
    return {};
  }
  parsed_ = true;
  ParseFlags(flags_, args_);
  CF_EXPECT(IsNameValid());

  if (args_.empty()) return {};
  const auto args_size = args_.size();
  for (int i = 0; i < args_size; i++) {
    const auto& substring_match = args_.back();
    CF_EXPECT(substring_match.size() >= 2 && *substring_match.cbegin() == '?');
    auto pattern = substring_match.substr(1);
    auto tokens = android::base::Split(pattern, ",");
    for (const auto& t : tokens) {
      if (t.empty()) continue;
      substring_queries_.insert(t);
    }
    args_.pop_back();
  }
  passed_ = true;
  return {};
}

bool SelectorOptionParser::IsNameValid() const {
  return instance_db::IsValidGroupName(name_) ||
         instance_db::IsValidInstanceName(name_) ||
         instance_db::IsValidDeviceName(name_);
}

}  // namespace selector
}  // namespace cuttlefish
