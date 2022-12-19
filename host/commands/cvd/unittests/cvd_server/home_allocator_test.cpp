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

#include <sys/types.h>
#include <unistd.h>

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "host/commands/cvd/unittests/cvd_server/home_allocator_helper.h"

namespace cuttlefish {

TEST_P(InitialPoolTest, TwentyHomes) {
  std::vector<Reservation> hold_home_dir_resources;
  auto& home_allocator = GetHomeAllocator();

  for (int i = 0; i < 20; i++) {
    auto result = home_allocator.AllocateDir(getuid());
    ASSERT_TRUE(result.ok());
    hold_home_dir_resources.emplace_back(std::move(*result));
  }
}

// this TEST_P is for naming convention consistency
INSTANTIATE_TEST_SUITE_P(HomeAllocatorTest, InitialPoolTest,
                         testing::Values(HomeAllocatorTestInput{}));

TEST_P(ExpandedPoolTest, HundredHomes) {
  std::vector<Reservation> hold_home_dir_resources;
  auto& home_allocator = GetHomeAllocator();

  // taking 20 homes initially in the pool
  for (int i = 0; i < 20; i++) {
    auto result = home_allocator.AllocateDir(getuid());
    ASSERT_TRUE(result.ok());
    hold_home_dir_resources.emplace_back(std::move(*result));
  }
  // expanding 80 homes, and then taking those
  for (int i = 0; i < 80; i++) {
    auto result = home_allocator.AllocateDir(getuid());
    ASSERT_TRUE(result.ok());
    hold_home_dir_resources.emplace_back(std::move(*result));
  }
}

// this TEST_P is for naming convention consistency
INSTANTIATE_TEST_SUITE_P(HomeAllocatorTest, ExpandedPoolTest,
                         testing::Values(HomeAllocatorTestInput{}));

}  // namespace cuttlefish
