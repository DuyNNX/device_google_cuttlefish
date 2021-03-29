//
// Copyright (C) 2021 The Android Open Source Project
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

#include "common/libs/confui/utils.h"

namespace cuttlefish {
template <typename Delim>
static std::vector<std::string> TokenizeInner(const std::string& m,
                                              Delim delim) {
  std::vector<std::string> result;
  std::string temp = m;
  while (!temp.empty()) {
    auto colon_pos = temp.find_first_of(delim);
    if (colon_pos == std::string::npos) {
      result.emplace_back(temp);
      break;
    }
    result.emplace_back(temp.substr(0, colon_pos));
    temp = temp.substr(colon_pos + 1);
    if (temp.empty()) {
      result.emplace_back("");
    }
  }
  return result;
}

std::vector<std::string> Tokenize(const std::string& s, char delim) {
  return TokenizeInner(s, delim);
}
std::vector<std::string> Tokenize(const std::string& s,
                                  const std::string delim) {
  return TokenizeInner(s, delim);
}
std::vector<std::string> Tokenize(const std::string& s, const char* delim) {
  std::string delim_str{delim};
  return Tokenize(s, delim_str);
}
}  // end of namespace cuttlefish
