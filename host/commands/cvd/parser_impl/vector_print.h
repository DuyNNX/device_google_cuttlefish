/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include <deque>
#include <iostream>
#include <optional>
#include <vector>

namespace std {

template <typename T>
static std::ostream& operator<<(std::ostream& out, const std::vector<T>& vec) {
  if (vec.size() <= 1) {
    if (vec.empty()) {
      out << "{}";
    } else {
      out << "{" << vec.front() << "}";
    }
    return out;
  }
  out << "{";
  for (int i = 0; i < vec.size() - 1; i++) {
    out << vec.at(i) << ", ";
  }
  out << vec.back() << "}";
  return out;
}

template <typename T>
static std::ostream& operator<<(std::ostream& out, const std::deque<T>& deq) {
  std::vector<T> vec(deq.begin(), deq.end());
  out << vec;
  return out;
}

template <typename T>
static std::ostream& operator<<(std::ostream& out,
                                const std::optional<T>& opt) {
  if (!opt) {
    out << "std::nullopt";
    return out;
  }
  out << opt.value();
  return out;
}

}  // namespace std
