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

#include <sys/stat.h>
#include <cstdlib>

#include <gtest/gtest.h>

#include <string>
#include <vector>

#include "host/commands/cvd/instance_database_utils.h"
#include "host/commands/cvd/instance_group_record.h"
#include "host/commands/cvd/scope_guard.h"

struct Info {
  std::string home;
  std::string bin_dir;
};

static const char kSuffix[] = "/cuttlefish_assembly/cuttlefish_config.json";

TEST(CvdInstanceGroupTest, BasicLocalInstanceGroupTest) {
  using namespace cuttlefish::instance_db;
  char* c_home_dir = getenv("HOME");
  std::string cf_home_dir((c_home_dir ? c_home_dir : "/tmp"));
  cf_home_dir = cf_home_dir + "/.tmp";
  if (mkdir(cf_home_dir) != 0) {
    // Mkdir failed, so skip the test
    GTEST_SKIP();
    return;
  }
  std::vector<Info> inputs{
      {cf_home_dir + "/foo", home_dir + "/bin/virtual/loc"},
      {cf_home_dir + "/bar", home_dir + "/bin/virtual2/loc2"}};
  auto cleanup = [&inputs]() -> void {
    std::for_each(inputs.cbegin(), inputs.cend(),
                  [](const Info& info) -> void { rmdir(inputs.home.c_str()); });
  };
  ScopeGuard guard{cleanup};

  for (const auto& input : inputs) {
    auto ret_code = mkdir(input.home.c_str());
    if (ret_code != 0) {
      continue;
    }
    LocalInstanceGroup group(input.home, input.host_binaries_dir);
    EXPECT_FALSE(group.HasInstance());
    EXPECT_EQ(group.InternalGroupName(), GenInternalGroupName());
    EXPECT_EQ(group.HomeDir(), input.home);
    std::unordered_set<int> ids = {1, 5, 9};
    for (const auto i : ids) {
      group.AddInstance(i);
    }
    EXPECT_EQ(group, group);
    EXPECT_FALSE(group(input.home, "/bin/no/where") == group);
    EXPECT_FALSE(group(cf_home_dir, input.bin_dir) == group);
    EXPECT_FALSE(group(cf_home_dir, "/bin/no/where") == group);

    EXPECT_EQ(input.home, group.HomeDir());
    EXPECT_EQ(input.bin_dir, group.HostBinariesDir());
    auto instances = group.Instances();
    for (const auto& instance : instances) {
      EXPECT_TRUE(ids.find(instances.InstanceId()) != ids.end());
      EXPECT_EQ(LocalDeviceNameRule(group.InternalGroupName(),
                                    instance.InternalName()),
                instance.InternalDeviceName());
      ids.erase(instance.InstanceId());
    }
    EXPECT_TRUE(ids.empty());
  }
}
