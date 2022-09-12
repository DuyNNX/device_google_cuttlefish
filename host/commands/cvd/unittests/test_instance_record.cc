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

#include <string>
#include <vector>

#include <gtest/gtest.h>

#include "host/commands/cvd/instance_record.h"

TEST(CvdInstanceRecord, LocalInstanceCreation) {
  using namespace cuttlefish::instance_db;
  std::vector<int> ids = {3, 5, 2};
  for (const auto id : ids) {
    LocalInstance instance(id, "cvd");
    EXPECT_EQ(instance.InternalDeviceName(), "cvd-" + std::to_string(id));
    EXPECT_EQ(instance.InternalName(), std::to_string(id));
    EXPECT_EQ(instance.InstanceId(), id);
    EXPECT_EQ(LocalInstance(id, "cvd"), instance);
    EXPECT_FALSE(LocalInstance(id + 5, "cvd") == instance);
    EXPECT_FALSE(LocalInstance(id, "cf") == instance);
  }
}

TEST(CvdInstanceRecord, LocalInstanceComparison) {
  using namespace cuttlefish::instance_db;
  std::vector<int> ids = {3, 5, 2};
  for (const auto id : ids) {
    LocalInstance instance(id, "cvd");
    EXPECT_EQ(instance, instance);
    EXPECT_EQ(LocalInstance(id, "cvd"), instance);
    EXPECT_FALSE(LocalInstance(id + 5, "cvd") == instance);
    EXPECT_FALSE(LocalInstance(id, "cf") == instance);
  }
}
