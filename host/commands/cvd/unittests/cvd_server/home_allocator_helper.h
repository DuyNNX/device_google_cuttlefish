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

#pragma once

#include <memory>
#include <string>

#include <fruit/fruit.h>
#include <gtest/gtest.h>

#include "host/commands/cvd/home_allocator.h"

namespace cuttlefish {

struct HomeAllocatorTestInput {};

class HomeAllocatorTestBase
    : public testing::TestWithParam<HomeAllocatorTestInput> {
 protected:
  using Reservation = HomeAllocator::Reservation<std::string>;
  HomeAllocatorTestBase();
  HomeAllocator& GetHomeAllocator() {
    return home_allocator_injector_.get<HomeAllocator&>();
  }

 private:
  fruit::Injector<HomeAllocator> home_allocator_injector_;
};

class InitialPoolTest : public HomeAllocatorTestBase {};
class ExpandedPoolTest : public HomeAllocatorTestBase {};

}  // namespace cuttlefish
