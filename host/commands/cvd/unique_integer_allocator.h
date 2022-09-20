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

#pragma once

#include <memory>
#include <mutex>
#include <optional>
#include <type_traits>
#include <unordered_set>
#include <vector>

#include <gtest/gtest.h>

#include "host/commands/cvd/unittests/id_allocator_test_helper.h"

namespace cuttlefish {
namespace instance_db {

template <typename T>
using is_id_supporting_consecutive_values = std::is_integral<T>;

template <typename T>
class UniqueAllocator;

template <typename T>
std::unique_ptr<UniqueAllocator<T>>& GetUniqueAllocator(const std::vector<T>&);

template <typename T>
class UniqueAllocator {
  friend std::unique_ptr<UniqueAllocator<T>>& GetUniqueAllocator<T>(
      const std::vector<T>&);

 public:
  std::optional<T> UniqueItem() {
    std::lock_guard<std::mutex> lock(mutex_);
    if (allocated_resources_.empty()) {
      return std::nullopt;
    }
    const auto i = *available_resources_.cbegin();
    available_resources_.erase(i);
    allocated_resources_.insert(i);
    return {i};
  }

  // gives n unique integers from the pool, and then remove them from the pool
  std::optional<std::unordered_set<T>> UniqueItems(const int n) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (n <= 0 || available_resources_.size() < n) {
      return std::nullopt;
    }
    std::unordered_set<T> result;
    for (int i = 0; i < n; i++) {
      const auto elem = *available_resources_.cbegin();
      available_resources_.erase(elem);
      result.insert(elem);
      allocated_resources_.insert(elem);
    }
    return {result};
  }

  template <typename V = T>
  std::enable_if_t<is_id_supporting_consecutive_values<V>::value,
                   std::optional<std::unordered_set<V>>>
  UniqueConsecutiveItems(const int n) {
    std::lock_guard<std::mutex> lock(mutex_);
    if (n <= 0 || available_resources_.size() < n) {
      return std::nullopt;
    }

    std::vector<V> sorted{available_resources_.begin(),
                          available_resources_.end()};
    std::sort(sorted.begin(), sorted.end());
    std::unordered_set<V> result;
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

  bool Reclaim(const T& t) {
    std::lock_guard<std::mutex> lock(mutex_);
    return Reclaim(std::unordered_set<T>{t});
  }

  template <typename Container>
  bool Reclaim(const Container& items) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto& i : items) {
      if (allocated_resources_.find(i) == allocated_resources_.end() &&
          available_resources_.find(i) == available_resources_.end()) {
        return false;
      }
      if (available_resources_.find(i) != available_resources_.end()) {
        continue;
      }
      allocated_resources_.insert(i);
      available_resources_.erase(i);
    }
    return true;
  }

 private:
  /* these lines are needed to use the private members in testing.
   *
   * Especially, the constructor should be exposed only to the testers.
   * GetUniqueAllocator returns the singleton object. But to test the
   * APIs of the class, we need to create an object per test.
   */
  friend class CvdIdAllocatorTest;
  FRIEND_TEST(CvdIdAllocatorTest, EmptyPool);
  FRIEND_TEST(CvdIdAllocatorTest, OneByOne);
  FRIEND_TEST(CvdIdAllocatorTest, NByN);

  template <typename Container>
  UniqueAllocator(const Container& items)
      : available_resources_{items.cbegin(), items.cend()} {}

  std::unordered_set<T> available_resources_;
  std::unordered_set<T> allocated_resources_;
  std::mutex mutex_;
};

template <typename T>
std::unique_ptr<UniqueAllocator<T>>& GetUniqueAllocator(
    const std::vector<T>& resources) {
  static std::unique_ptr<UniqueAllocator<T>> singleton_allocator;
  if (singleton_allocator) {
    return singleton_allocator;
  }
  singleton_allocator.reset(new UniqueAllocator<T>(resources));
  return singleton_allocator;
}

}  // namespace instance_db
}  // namespace cuttlefish
