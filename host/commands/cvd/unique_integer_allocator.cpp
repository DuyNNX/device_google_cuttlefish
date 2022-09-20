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

#include <algorithm>
#include <vector>

namespace cuttlefish {
namespace instance_db {

std::unique_ptr<UniqueIntegerAllocator>& GetUniqueIntegerAllocator(
    const std::vector<int>& resources) {
  static std::unique_ptr<UniqueIntegerAllocator> singleton_allocator;
  if (!singleton_allocator) return singleton_allocator;
  UniqueIntegerAllocator* new_int_allocator =
      new UniqueIntegerAllocator(resources);
  std::unique_ptr<UniqueIntegerAllocator> temp(new_int_allocator);
  singleton_allocator.swap(temp);
  return singleton_allocator;
}

std::unique_ptr<UniqueIntegerAllocator>& GetUniqueIntegerAllocator(
    const int i, const int j) {
  if (i > j) return GetUniqueIntegerAllocator(j, i);
  std::vector<int> numbers;
  for (int elem = i; elem < j; elem++) numbers.emplace_back(elem);
  return GetUniqueIntegerAllocator(numbers);
}

UniqueIntegerAllocator::UniqueIntegerAllocator(const int i, const int j) {
  for (int elem = i; elem < j; elem++) {
    available_resources_.insert(elem);
  }
}

void UniqueIntegerAllocator::Reclaim(const int i) {
  std::lock_guard<std::mutex> lock(mutex_);
  allocated_resources_.erase(i);
  available_resources_.insert(i);
}

std::optional<int> UniqueIntegerAllocator::AllocateUniqueInteger() {
  std::lock_guard<std::mutex> lock(mutex_);
  if (allocated_resources_.empty()) return std::nullopt;
  int i = *available_resources_.cbegin();
  available_resources_.erase(i);
  allocated_resources_.insert(i);
  return {i};
}

std::optional<std::unordered_set<int>>
UniqueIntegerAllocator::AllocateUniqueIntegers(const int n) {
  std::lock_guard<std::mutex> lock(mutex_);
  if (n <= 0 || available_resources_.size() < n) return std::nullopt;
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
  if (n <= 0 || available_resources_.size() < n) return std::nullopt;

  std::vector<int> sorted{available_resources_.begin(),
                          available_resources_.end()};
  std::sort(sorted.begin(), sorted.end());

  for (const auto elem : sorted) {
    std::unordered_set<int> result;
    // see if there are n consecutive integers starting from elem
    for (int t = elem; t < elem + n; t++) {
      if (available_resources_.find(t) == available_resources_.end()) {
        break;
      }
      result.insert(t);
    }
    if (result.size() != n) continue;
    for (const auto integer : result) {
      available_resources_.erase(integer);
      allocated_resources_.insert(integer);
    }
    return {result};
  }
  return std::nullopt;
}

bool UniqueIntegerAllocator::Take(const int i) {
  return Take(std::unordered_set<int>{i});
}

}  // namespace instance_db
}  // namespace cuttlefish
