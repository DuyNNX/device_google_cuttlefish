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

#pragma once

#include <iostream>
#include <optional>
#include <unordered_set>
#include <vector>

#ifdef CUTTLEFISH_HOST_GTEST
namespace std {

// For ASSERT_EQ(...) << vector<T>() or so
// GTEST namespace look up requires operator<< to be under namespace std
template <typename T>
static std::ostream& operator<<(std::ostream& out, const std::vector<T>& vec) {
  out << "{";
  if (vec.empty()) {
    out << "}";
    return out;
  }
  for (int i = 0; i < vec.size() - 1; i++) {
    out << vec.at(i) << ", ";
  }
  out << vec.back() << "}";
  return out;
}

template <typename T>
static std::ostream& operator<<(std::ostream& out,
                                const std::unordered_set<T>& set) {
  std::vector<T> v{set.begin(), set.end()};
  out << v;
  return out;
}

template <typename T>
static std::ostream& operator<<(std::ostream& out,
                                const std::optional<T>& opt) {
  if (!opt) {
    out << "std::nullopt";
    return out;
  }
  out << *opt;
  return out;
}

}  // namespace std
#endif
