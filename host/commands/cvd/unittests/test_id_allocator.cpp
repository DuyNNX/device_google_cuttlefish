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

#include "host/commands/cvd/unique_integer_allocator.h"
#include "host/commands/cvd/unittests/id_allocator_test_helper.h"

namespace cuttlefish::instance_db {

TEST_F(CvdIdAllocatorTest, EmptyPool) {
  std::vector<unsigned> inputs{};
  cuttlefish::instance_db::UniqueAllocator<unsigned> allocator(inputs);
  ASSERT_FALSE(allocator.UniqueItem());
  ASSERT_FALSE(allocator.UniqueItems(2));
  ASSERT_FALSE(allocator.UniqueConsecutiveItems(2));
}

TEST_F(CvdIdAllocatorTest, OneByOne) {
  std::vector<std::vector<unsigned>> sets_of_resources{
      {10}, {1, 7, 3}, {1, 22, 3, 43, 5}};
  for (const auto& resources : sets_of_resources) {
    std::unordered_set<unsigned> allocated_id;
    cuttlefish::instance_db::UniqueAllocator<unsigned> allocator(resources);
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
  cuttlefish::instance_db::UniqueAllocator<unsigned> allocator(ids);

  auto one_opt = allocator.UniqueItem();
  ASSERT_TRUE(one_opt);
  ASSERT_TRUE(initial_inputs.find(one_opt.value()) != initial_inputs.end());

  auto five_opt = allocator.UniqueItems(5);
  ASSERT_TRUE(five_opt);
  for (const auto& e : five_opt.value()) {
    ASSERT_NE(initial_inputs.count(e), 0);
  }

  auto ten_opt = allocator.UniqueItems(10);
  ASSERT_TRUE(ten_opt);
  for (const auto& e : ten_opt.value()) {
    ASSERT_NE(initial_inputs.count(e), 0);
  }

  auto try_five_opt = allocator.UniqueItems(5);
  ASSERT_FALSE(try_five_opt);

  auto four_opt = allocator.UniqueItems(4);
  ASSERT_TRUE(four_opt);
  for (const auto& e : four_opt.value()) {
    ASSERT_NE(initial_inputs.count(e), 0);
  }
}

}  // namespace cuttlefish::instance_db
