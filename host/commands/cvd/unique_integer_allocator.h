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

/*
 * In general, forward declaration is discouraged but here's why.
 *
 * UniqueIntegerAllocator is supposed to be a singleton object across
 * a given process. However, for testing purpose, each TEST() function
 * should have an individual UniqueIntegerAllocator effectively.
 *
 * UniqueIntegerAllocator has a private constructor, and public static
 * Factory function to return a singleton object, which unit tests can't
 * use.
 *
 * Thus, in the unit tests, we created IdAllocatorTestDriver; it is in
 * cuttlefish::instance_db::unittest namespace and should still be a
 * friend class to UniqueIntegerAllocator.
 *
 */
namespace cuttlefish::instance_db::unittest {
class IdAllocatorTestDriver;
}  // namespace cuttlefish::instance_db::unittest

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
  friend class unittest::IdAllocatorTestDriver;

 public:
  std::optional<int> UniqueInteger();
  // gives n unique integers from the pool, and then remove them from the pool
  std::optional<std::unordered_set<int>> UniqueIntegers(const int n);
  // The same as UniqueIntegers but tries to give consecutive integers
  std::optional<std::unordered_set<int>> UniqueConsecutiveIntegers(const int n);
  void Reclaim(const int i);

  template <typename IntContainer>
  void Reclaim(const IntContainer& integers) {
    for (const auto i : integers) {
      Reclaim(i);
    }
  }

 private:
  template <typename Container>
  UniqueIntegerAllocator(const Container& integers) {
    available_resources_.insert(integers.cbegin(), integers.cend());
  }

  std::unordered_set<int> available_resources_;
  std::unordered_set<int> allocated_resources_;
  std::mutex mutex_;
};

std::unique_ptr<UniqueIntegerAllocator>& GetUniqueIntegerAllocator(const int i,
                                                                   const int j);
std::unique_ptr<UniqueIntegerAllocator>& GetUniqueIntegerAllocator(
    const std::vector<int>& resources);

}  // namespace instance_db
}  // namespace cuttlefish
