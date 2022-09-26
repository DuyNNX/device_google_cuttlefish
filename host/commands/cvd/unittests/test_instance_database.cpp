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

#include "common/libs/utils/environment.h"
#include "host/commands/cvd/instance_database.h"
#include "host/commands/cvd/instance_database_utils.h"

using LocalInstance = cuttlefish::instance_db::LocalInstance;
using LocalInstanceGroup = cuttlefish::instance_db::LocalInstanceGroup;
using InstanceDatabase = cuttlefish::instance_db::InstanceDatabase;

namespace {

const std::string TestHome() { return cuttlefish::StringFromEnv("HOME", ""); }

const std::string TestBinDir() {
  return cuttlefish::StringFromEnv("ANDROID_HOST_OUT", ".");
}

}  // namespace

TEST(CvdInstanceDatabaseTest, IsEmpty) {
  InstanceDatabase db;
  ASSERT_TRUE(db.IsEmpty());
  ASSERT_TRUE(db.InstanceGroups().empty());
  db.AddInstanceGroup(TestHome(), TestBinDir());
  ASSERT_FALSE(db.IsEmpty());
  ASSERT_FALSE(db.InstanceGroups().empty());
}
