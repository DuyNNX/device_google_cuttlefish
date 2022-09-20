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
#include <unordered_set>
#include <vector>

namespace cuttlefish {
namespace instance_db {

/**
 * generate unique integers in the range of [i, j]
 *
 * The implementation is NOT appropriate for a large-sized range
 */

class UniqueIntegerAllocator {
  friend std::unique_ptr<UniqueIntegerAllocator>& GetUniqueIntegerAllocator(
      const int, const int);
  friend std::unique_ptr<UniqueIntegerAllocator>& GetUniqueIntegerAllocator(
      const std::vector<int>&);

 public:
  // for automatic instance id assignment
  std::optional<int> AllocateUniqueInteger();
  std::optional<std::unordered_set<int>> AllocateUniqueIntegers(const int n);
  std::optional<std::unordered_set<int>> UniqueConsecutiveIntegers(const int n);

  // returns the once-claimed resources
  void Reclaim(const int i);

  template <typename IntContainer>
  void Reclaim(const IntContainer& integers) {
    for (const auto i : integers) {
      Reclaim(i);
    }
  }

  // when the instance numbers were given specifically (e.g. --instance_nums)

  /**
   *  if available, return true, and move i to allocated_resources_
   */
  bool Take(const int i);

  /**
   * Only if all of them are available, returns true, and marks all as taken
   */
  template <typename Integers>
  bool Take(const Integers& numbers) {
    std::lock_guard<std::mutex> lock(mutex_);
    for (const auto i : numbers) {
      if (available_resources_.find(i) == available_resources_.end()) {
        return false;
      }
    }
    for (const auto i : numbers) {
      available_resources_.erase(i);
      allocated_resources_.insert(i);
    }
    return true;
  }

 private:
  UniqueIntegerAllocator(const int i, const int j);

  template <typename Container>
  UniqueIntegerAllocator(const Container& integers) {
    for (const auto i : integers) available_resources_.insert(i);
  }

  std::unordered_set<int> available_resources_;
  std::unordered_set<int> allocated_resources_;
  std::mutex mutex_;
};

std::unique_ptr<UniqueIntegerAllocator>& GetUniqueIntegerAllocator(const int,
                                                                   const int);
std::unique_ptr<UniqueIntegerAllocator>& GetUniqueIntegerAllocator(
    const std::vector<int>& resources);

}  // namespace instance_db
}  // namespace cuttlefish
