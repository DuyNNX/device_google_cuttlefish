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

#include <memory>
#include <unordered_set>
#include <vector>

#include <gtest/gtest.h>

#include "host/commands/cvd/unique_id_allocator.h"
#include "host/commands/cvd/unittests/id_allocator_test_helper.h"

namespace cuttlefish::cvd::instance_db {

TEST_F(CvdIdAllocatorTest, EmptyPool) {
  std::vector<unsigned> inputs{};
  UniqueAllocator<unsigned> allocator(inputs);
  ASSERT_FALSE(allocator.UniqueItem());
  ASSERT_FALSE(allocator.UniqueItems(2));
  ASSERT_FALSE(allocator.UniqueConsecutiveItems(2));
}

TEST_F(CvdIdAllocatorTest, OneByOne) {
  std::vector<std::vector<unsigned>> sets_of_resources{
      {10}, {1, 7, 3}, {1, 22, 3, 43, 5}};
  for (const auto& resources : sets_of_resources) {
    std::unordered_set<unsigned> allocated_id;
    UniqueAllocator<unsigned> allocator(resources);
    const auto sz = resources.size();
    for (int i = 0; i < sz; i++) {
      auto id_opt = allocator.UniqueItem();
      ASSERT_TRUE(id_opt);
      allocated_id.insert(id_opt.value());
    }
    ASSERT_EQ(allocated_id.size(), sz);
    ASSERT_FALSE(allocator.UniqueItem());
    if (!allocated_id.empty()) {
      const unsigned first = *allocated_id.cbegin();
      allocator.Reclaim(first);
      allocated_id.erase(first);
      const auto id_opt = allocator.UniqueItem();
      ASSERT_TRUE(id_opt);
      ASSERT_EQ(id_opt.value(), first);
    }
  }
}

TEST_F(CvdIdAllocatorTest, NByN) {
  std::vector<unsigned> ids;
  // {1, 3, 5, ..., 19}
  for (unsigned i = 1; i < 21; i += 2) {
    ids.emplace_back(i);
  }
  const std::unordered_set<unsigned> initial_inputs{ids.begin(), ids.end()};
  UniqueAllocator<unsigned> allocator(ids);

  auto get_and_test = [&initial_inputs, &allocator](const int n) {
    auto result_opt = allocator.UniqueItems(n);
    ASSERT_TRUE(result_opt);
    for (const auto& e : result_opt.value()) {
      ASSERT_NE(initial_inputs.count(e), 0);
    }
  };

  // get n ids, and see if the ids make sense
  get_and_test(1);
  get_and_test(4);
  get_and_test(2);

  // expected to fail
  auto try_four_opt = allocator.UniqueItems(4);
  ASSERT_FALSE(try_four_opt);
  get_and_test(3);

  allocator.ReclaimAll(
      std::vector<unsigned>(initial_inputs.begin(), initial_inputs.end()));
  get_and_test(1);
  get_and_test(7);
  get_and_test(2);
}

TEST_F(CvdIdAllocatorTest, Consecutive) {
  std::vector<unsigned> ids{1, 2, 3, 6, 7, 8, 9, 10, 14, 15, 18};
  UniqueAllocator<unsigned> allocator(ids);
  const std::unordered_set<unsigned> initial_inputs{ids.begin(), ids.end()};

  ASSERT_FALSE(allocator.UniqueConsecutiveItems(0));
  ASSERT_FALSE(allocator.UniqueConsecutiveItems(6));
  auto five_opt = allocator.UniqueConsecutiveItems(5);
  std::unordered_set<unsigned> ref_five{6, 7, 8, 9, 10};
  ASSERT_TRUE(five_opt);
  ASSERT_EQ(five_opt.value(), ref_five);

  ASSERT_FALSE(allocator.UniqueConsecutiveItems(4));
  auto three_opt = allocator.UniqueConsecutiveItems(3);
  ASSERT_TRUE(three_opt);
  std::unordered_set<unsigned> ref_three{1, 2, 3};
  ASSERT_EQ(three_opt.value(), ref_three);
  ASSERT_TRUE(allocator.ReclaimAll(ref_three));

  for (int i = 0; i < ids.size() - 5; i++) {
    ASSERT_TRUE(allocator.UniqueConsecutiveItems(1));
  }
  ASSERT_FALSE(allocator.UniqueConsecutiveItems(1));
}

TEST_F(CvdIdAllocatorTest, Take) {
  std::unordered_set<unsigned> ids{1, 2, 3, 6, 7, 8, 9, 10, 14, 15, 18};
  UniqueAllocator<unsigned> allocator(ids);

  ASSERT_FALSE(allocator.Take(20));
  ASSERT_TRUE(allocator.Take(2));
  ids.erase(2);
  ASSERT_EQ(allocator.available_resources_, ids);

  ASSERT_TRUE(allocator.TakeAll(std::vector<unsigned>{1, 3}));
  ids.erase(1);
  ids.erase(3);
  ASSERT_EQ(allocator.available_resources_, ids);

  ASSERT_FALSE(allocator.TakeRange(6, 12));
  ASSERT_FALSE(allocator.TakeRange(5, 9));
  ASSERT_TRUE(allocator.TakeRange(6, 11));
  for (unsigned i = 6; i < 11; i++) {
    ids.erase(i);
  }
  ASSERT_EQ(allocator.available_resources_, ids);
  for (const auto& id : ids) {
    ASSERT_TRUE(allocator.Take(id));
  }
  for (const auto& id : ids) {
    ASSERT_FALSE(allocator.Take(id));
  }
}

}  // namespace cuttlefish::cvd::instance_db
