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

#include "host/commands/cvd/unique_integer_allocator.h"

namespace cuttlefish::instance_db::unittest {

class IdAllocatorTestDriver {
 public:
  template <typename Container>
  IdAllocatorTestDriver(Container&&... container)
      : UniqueIntegerAllocator(std::forward<Container>(container)...) {}

  std::optional<int> UniqueInteger() { return id_allocator_.UniqueInteger(); }

  // gives n unique integers from the pool, and then remove them from the pool
  std::optional<std::unordered_set<int>> UniqueIntegers(const int n) {
    return id_allocator_.UniqueIntegers(n);
  }
  // The same as UniqueIntegers but tries to give consecutive integers
  std::optional<std::unordered_set<int>> UniqueConsecutiveIntegers(
      const int n) {
    return id_allocator_.UniqueConsecutiveIntegers(n);
  }

 private:
  UniqueIntegerAllocator id_allocator_;
};

}  // namespace cuttlefish::instance_db::unittest

TEST(CvdInstanceGroupUnitTest, Fields) {
  using cuttlefish::instance_db::GetUniqueIntegerAllocator;
  IdAllocatorTestDriver id_allocator({1, 2, 3, 4, 5, 6, 7, 8, 9});
}
