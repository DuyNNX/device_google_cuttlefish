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

#include <gtest/gtest.h>

#include "host/commands/cvd/instance_database.h"
#include "host/commands/cvd/instance_database_utils.h"

TEST(CvdInstanceDatabase, LocalDatabaseBasicTest) {
  using namespace cuttlefish::instance_db;
  InstanceDatabase instance_db;
  EXPECT_TRUE(instance_db.IsEmpty());
  auto groups_result = instance_db.FindGroups({"HOME", "/no/where"});
  EXPECT_FALSE(groups_result.ok());
  auto instances_result = instance_db.FindInstances({"instance_id", "22"});
  EXPECT_FALSE(instances_result.ok());
}

TEST(CvdInstanceDatabase, Utils) {
  using namespace cuttlefish::instance_db;
  EXPECT_EQ(GenInternalGroupName(), "cvd");
  EXPECT_EQ(LocalDeviceNameRule("ab", "cd"), "ab-cd");
  EXPECT_EQ(LocalDeviceNameRule("", "8"), "-8");
  EXPECT_EQ(LocalDeviceNameRule("cvd", "9"), "cvd-9");
}
