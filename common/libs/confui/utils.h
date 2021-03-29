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

#pragma once

#include <sstream>
#include <string>
#include <type_traits>
#include <vector>

#include <android-base/logging.h>

namespace cuttlefish {
template <typename T>
constexpr typename std::underlying_type_t<T> Enum2Base(T t) {
  return static_cast<typename std::underlying_type_t<T>>(t);
}

// tokenize a string based on d := ':'
// e.g. "x:y:"  returns ["x", "y", ""]
std::vector<std::string> Tokenize(const std::string& s, char delim = ':');
std::vector<std::string> Tokenize(const std::string& s,
                                  const std::string delim = ":");
std::vector<std::string> Tokenize(const std::string& s,
                                  const char* delim = ":");
}  // end of namespace cuttlefish

namespace cuttlefish {
namespace confui {
// make t... to a single string
template <typename... T>
std::string ArgsToString(T&&... t) {
  std::stringstream ss;
  // without redundant static_cast, clang front-end will complain
  // the folded expression is an "unused value"
  static_cast<void>((ss << ... << std::forward<T>(t)));
  return ss.str();
}

template <typename... Args>
std::string ToConLog(Args&&... args) {
  return ArgsToString("ConfUI: ", std::forward<Args>(args)...);
}

#define DEFINE_CONFUI_LOG_FUNC(NAME)                    \
  template <typename... Args>                           \
  void NAME##_(Args&&... args) {                        \
    LOG(NAME) << ToConLog(std::forward<Args>(args)...); \
  }

DEFINE_CONFUI_LOG_FUNC(FATAL)
DEFINE_CONFUI_LOG_FUNC(ERROR)
DEFINE_CONFUI_LOG_FUNC(WARNING)
DEFINE_CONFUI_LOG_FUNC(DEBUG)
DEFINE_CONFUI_LOG_FUNC(INFO)
DEFINE_CONFUI_LOG_FUNC(VERBOSE)

}  // end of namespace confui
}  // end of namespace cuttlefish
