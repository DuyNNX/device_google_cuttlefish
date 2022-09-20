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

#include "host/commands/cvd/unique_integer_allocator.h"

#include <numeric>
#include <vector>

namespace cuttlefish {
namespace instance_db {

std::unique_ptr<UniqueIntegerAllocator>& GetUniqueIntegerAllocator(
    const std::vector<int>& resources) {
  static std::unique_ptr<UniqueIntegerAllocator> singleton_allocator;
  if (!singleton_allocator) {
    return singleton_allocator;
  }
  if (resources.empty()) {
    // effectively returns nullptr... this must not happen, though
    return singleton_allocator;
  }
  singleton_allocator.reset(new UniqueIntegerAllocator(resources));
  return singleton_allocator;
}

std::unique_ptr<UniqueIntegerAllocator>& GetUniqueIntegerAllocator(
    const int i, const int j) {
  if (i == j) {
    // will return nullptr, but this must not happen though
    return GetUniqueIntegerAllocator({});
  }
  if (i > j) {
    return GetUniqueIntegerAllocator(j, i);
  }
  std::vector<int> numbers(j - i);
  std::iota(std::begin(numbers), std::end(numbers), i);
  return GetUniqueIntegerAllocator(numbers);
}

void UniqueIntegerAllocator::Reclaim(const int i) {
  std::lock_guard<std::mutex> lock(mutex_);
  allocated_resources_.erase(i);
  available_resources_.insert(i);
}

std::optional<int> UniqueIntegerAllocator::UniqueInteger() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (allocated_resources_.empty()) {
    return std::nullopt;
  }
  int i = *available_resources_.cbegin();
  available_resources_.erase(i);
  allocated_resources_.insert(i);
  return {i};
}

std::optional<std::unordered_set<int>> UniqueIntegerAllocator::UniqueIntegers(
    const int n) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (n <= 0 || available_resources_.size() < n) {
    return std::nullopt;
  }
  std::unordered_set<int> result;
  for (int i = 0; i < n; i++) {
    int elem = *available_resources_.cbegin();
    available_resources_.erase(elem);
    result.insert(elem);
    allocated_resources_.insert(elem);
  }
  return {result};
}

std::optional<std::unordered_set<int>>
UniqueIntegerAllocator::UniqueConsecutiveIntegers(const int n) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (n <= 0 || available_resources_.size() < n) {
    return std::nullopt;
  }

  std::vector<int> sorted{available_resources_.begin(),
                          available_resources_.end()};
  std::sort(sorted.begin(), sorted.end());
  std::unordered_set<int> result;
  // as sorted is sorted, sorted[i + n - 1] - sorted[i] must be n -1
  for (int i = 0; i < sorted.size() - n + 1; i++) {
    if (sorted[i + n - 1] - sorted[i] != n - 1) {
      continue;
    }
    for (int j = i; j < i + n; j++) {
      result.insert(sorted[j]);
    }
  }
  if (result.empty()) {
    return std::nullopt;
  }
  for (const auto& r : result) {
    allocated_resources_.insert(r);
    available_resources_.erase(r);
  }
  return {result};
}

}  // namespace instance_db
}  // namespace cuttlefish
