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

#include <unordered_set>

#include "common/libs/utils/contains.h"
#include "common/libs/utils/unique_resource_allocator.h"
#include "common/libs/utils/unique_resource_allocator_test.h"

namespace cuttlefish {

TEST_P(OneEachTest, GetAnyAvailableOne) {
  const auto resources = GetParam();
  auto allocator = UniqueResourceAllocator<unsigned>::New(resources);
  if (!allocator) {
    GTEST_SKIP() << "Memory allocation failed but we aren't testing it.";
  }
  std::unordered_set<unsigned> expected_ids{resources.cbegin(),
                                            resources.cend()};
  using Reservation = UniqueResourceAllocator<unsigned>::Reservation;

  std::vector<Reservation> allocated;
  for (int i = 0; i < resources.size(); i++) {
    auto id_opt_result = allocator->UniqueItem();
    // no weird errors
    ASSERT_TRUE(id_opt_result.ok());
    auto id_opt = std::move(*id_opt_result);
    // test if resources are allocated
    ASSERT_TRUE(id_opt);
    ASSERT_TRUE(Contains(expected_ids, id_opt->Get()));
    allocated.emplace_back(std::move(*id_opt));
  }
  auto id_opt_result = allocator->UniqueItem();
  ASSERT_TRUE(id_opt_result.ok() && (*id_opt_result == std::nullopt));
}

INSTANTIATE_TEST_SUITE_P(
    CvdIdAllocator, OneEachTest,
    testing::Values(std::vector<unsigned>{}, std::vector<unsigned>{1},
                    std::vector<unsigned>{1, 22, 3, 43, 5}));

TEST_F(CvdIdAllocatorTest, ClaimAll) {
  std::vector<unsigned> inputs{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  auto allocator = UniqueResourceAllocator<unsigned>::New(inputs);
  if (!allocator) {
    GTEST_SKIP() << "Memory allocation failed but we aren't testing it.";
  }

  // request inputs.size() items
  auto allocated_items_opt_result = allocator->UniqueItems(inputs.size());
  // no weird errors
  ASSERT_TRUE(allocated_items_opt_result.ok());
  // test if resources are allocated
  auto allocated_items_opt = std::move(*allocated_items_opt_result);
  ASSERT_TRUE(allocated_items_opt);
  ASSERT_EQ(allocated_items_opt->size(), inputs.size());
  // did it claim all?
  auto extra_item_result = allocator->UniqueItem();
  ASSERT_TRUE(extra_item_result.ok() && (*extra_item_result == std::nullopt));
}

TEST_F(CvdIdAllocatorTest, StrideBeyond) {
  std::vector<unsigned> inputs{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  auto allocator = UniqueResourceAllocator<unsigned>::New(inputs);
  if (!allocator) {
    GTEST_SKIP() << "Memory allocation failed but we aren't testing it.";
  }

  auto three_opt_result = allocator->UniqueItems(3);
  auto four_opt_result = allocator->UniqueItems(4);
  auto five_opt_result = allocator->UniqueItems(5);
  auto two_opt_result = allocator->UniqueItems(2);
  auto another_two_opt_result = allocator->UniqueItems(2);

  // no weird errors
  ASSERT_TRUE(three_opt_result.ok());
  ASSERT_TRUE(four_opt_result.ok());
  ASSERT_TRUE(five_opt_result.ok());
  ASSERT_TRUE(two_opt_result.ok());
  ASSERT_TRUE(another_two_opt_result.ok());
  // test if resources are allocated
  ASSERT_TRUE(*three_opt_result);
  ASSERT_TRUE(*four_opt_result);
  ASSERT_FALSE(*five_opt_result);
  ASSERT_TRUE(*two_opt_result);
  ASSERT_FALSE(*another_two_opt_result);
}

TEST_F(CvdIdAllocatorTest, Consecutive) {
  std::vector<unsigned> inputs{1, 2, 4, 5, 6, 7, 9, 10, 11};
  auto allocator = UniqueResourceAllocator<unsigned>::New(inputs);
  if (!allocator) {
    GTEST_SKIP() << "Memory allocation failed but we aren't testing it.";
  }

  auto four_consecutive_result = allocator->UniqueConsecutiveItems(4);
  auto three_consecutive_result = allocator->UniqueConsecutiveItems(3);
  auto another_three_consecutive_result = allocator->UniqueConsecutiveItems(3);
  auto two_consecutive_result = allocator->UniqueConsecutiveItems(2);

  ASSERT_TRUE(four_consecutive_result.ok() && *four_consecutive_result);
  ASSERT_TRUE(three_consecutive_result.ok() && *three_consecutive_result);
  ASSERT_TRUE(another_three_consecutive_result.ok());
  ASSERT_FALSE(*another_three_consecutive_result);
  ASSERT_TRUE(two_consecutive_result.ok() && *two_consecutive_result);
  // it's empty
  auto expected_empty_result = allocator->UniqueItem();
  ASSERT_TRUE(expected_empty_result.ok());
  ASSERT_FALSE(*expected_empty_result) << "one or more left";
}

TEST_F(CvdIdAllocatorTest, Take) {
  std::vector<unsigned> inputs{4, 5, 9};
  auto allocator = UniqueResourceAllocator<unsigned>::New(inputs);
  if (!allocator) {
    GTEST_SKIP() << "Memory allocation failed but we aren't testing it.";
  }

  auto four_result = allocator->Take(4);
  auto nine_result = allocator->Take(9);
  // wrong
  auto twenty_result = allocator->Take(20);

  ASSERT_TRUE(four_result.ok() && *four_result);
  ASSERT_TRUE(nine_result.ok() && *nine_result);
  ASSERT_TRUE(twenty_result.ok());
  ASSERT_FALSE(*twenty_result);
}

TEST_F(CvdIdAllocatorTest, TakeAll) {
  std::vector<unsigned> inputs{4, 5, 9, 10};
  auto allocator = UniqueResourceAllocator<unsigned>::New(inputs);
  if (!allocator) {
    GTEST_SKIP() << "Memory allocation failed but we aren't testing it.";
  }

  auto take_4_5_11_result =
      allocator->TakeAll<std::vector<unsigned>>({4, 5, 11});
  auto take_4_5_10_result =
      allocator->TakeAll<std::vector<unsigned>>({4, 5, 10});
  auto take_9_10_result = allocator->TakeAll<std::vector<unsigned>>({9, 10});
  auto take_9_result = allocator->TakeAll<std::vector<unsigned>>({9});

  // no weird errors
  ASSERT_TRUE(take_4_5_11_result.ok());
  ASSERT_TRUE(take_4_5_10_result.ok());
  ASSERT_TRUE(take_9_10_result.ok());
  ASSERT_TRUE(take_9_result.ok());
  // test if resources are allocated
  ASSERT_FALSE(*take_4_5_11_result);
  ASSERT_TRUE(*take_4_5_10_result);
  ASSERT_FALSE(*take_9_10_result);
  ASSERT_TRUE(*take_9_result);
}

TEST_F(CvdIdAllocatorTest, TakeRange) {
  std::vector<unsigned> inputs{1, 2, 4, 5, 6, 7, 8, 9, 10, 11};
  auto allocator = UniqueResourceAllocator<unsigned>::New(inputs);
  if (!allocator) {
    GTEST_SKIP() << "Memory allocation failed but we aren't testing it.";
  }

  auto take_range_5_12_result = allocator->TakeRange(5, 12);
  // shall fail as 3 is missing
  auto take_range_2_4_result = allocator->TakeRange(2, 4);

  // no weird errors
  ASSERT_TRUE(take_range_5_12_result.ok());
  ASSERT_TRUE(take_range_2_4_result.ok());
  // test if resources are allocated
  ASSERT_TRUE(*take_range_5_12_result);
  ASSERT_FALSE(*take_range_2_4_result);
}

TEST_F(CvdIdAllocatorTest, Reclaim) {
  std::vector<unsigned> inputs{1, 2, 4, 5, 6, 7, 8, 9, 10, 11};
  auto allocator = UniqueResourceAllocator<unsigned>::New(inputs);
  if (!allocator) {
    GTEST_SKIP() << "Memory allocation failed but we aren't testing it.";
  }
  {
    auto take_range_5_12_result = allocator->TakeRange(5, 12);
    ASSERT_TRUE(take_range_5_12_result.ok() && *take_range_5_12_result);
    auto take_again_range_5_12_result = allocator->TakeRange(5, 12);
    ASSERT_TRUE(take_again_range_5_12_result.ok());
    ASSERT_FALSE(*take_again_range_5_12_result);
  }
  // take_range_5_12 went out of scope, so resources were reclaimed
  auto take_after_reclaim_5_12_result = allocator->TakeRange(5, 12);
  ASSERT_TRUE(take_after_reclaim_5_12_result.ok() &&
              *take_after_reclaim_5_12_result);
}

TEST(CvdIdAllocatorExpandTest, Expand) {
  std::vector<unsigned> inputs{1, 2, 3, 4, 5, 6, 7, 8, 9, 10};
  auto allocator = UniqueResourceAllocator<unsigned>::New(inputs);
  if (!allocator) {
    GTEST_SKIP() << "Memory allocation failed but we aren't testing it.";
  }
  std::vector<unsigned> expected_return_from_expand{2, 4, 6, 8};
  auto hold_6_to_10_result = allocator->TakeRange(6, 11);
  if (!hold_6_to_10_result.ok() || !(*hold_6_to_10_result)) {
    GTEST_SKIP() << "TakeRange(6, 11) failed but it's not what is tested here";
  }

  auto expand =
      allocator->ExpandPool(std::vector<unsigned>{2, 4, 6, 8, 12, 14});
  auto take_12_result = allocator->Take(12);
  auto take_14_result = allocator->Take(14);
  auto take_6_result = allocator->Take(6);

  // no weird error
  ASSERT_TRUE(take_12_result.ok());
  ASSERT_TRUE(take_14_result.ok());
  ASSERT_TRUE(take_6_result.ok());
  // test if expansion and allocation works
  ASSERT_EQ(expand, expected_return_from_expand);
  ASSERT_TRUE(*take_12_result);
  ASSERT_TRUE(*take_14_result);
  ASSERT_FALSE(*take_6_result);
}

}  // namespace cuttlefish
