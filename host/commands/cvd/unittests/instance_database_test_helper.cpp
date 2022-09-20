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

#include "host/commands/cvd/unittests/instance_database_test_helper.h"

#include <array>
#include <cstdio>
#include <cstdlib>
#include <random>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/environment.h"
#include "common/libs/utils/files.h"

namespace cuttlefish {
namespace instance_db {
namespace unittest {

std::string GetRandomInstanceNameToken(const unsigned long len) {
  std::string alphabets{
      "0123456789"
      "ABCDEFGHIJKLMNOPQRSTUVWXYZ"
      "abcdefghijklmnopqrstuvwxyz"
      "_"};
  std::string token;
  std::sample(alphabets.begin(), alphabets.end(), std::back_inserter(token),
              std::min(len, alphabets.size()),
              std::mt19937{std::random_device{}()});
  return token;
}

GroupFields::GroupFields(const std::string& desired_group_name,
                         const std::string& home_dir,
                         const std::string& host_bin_dir)
    : group_name(desired_group_name),
      home(home_dir),
      host_binaries_dir(host_bin_dir) {}

std::string DbTester::GetRandomGroupName(const unsigned long len) {
  std::string token;
  do {
    // first character for a group can't be [0-9]
    std::string prefix{"g"};
    std::string suffix = GetRandomInstanceNameToken(len - 1);
    token = prefix + suffix;
  } while (group_names_.find(token) != group_names_.end());
  group_names_.insert(token);
  return token;
}

DbTester::DbTester()
    : android_host_out_(StringFromEnv("ANDROID_HOST_OUT", ".")) {
  ClearTmpDirectories();
  SetUp();
}

DbTester::~DbTester() { ClearTmpDirectories(); }

void DbTester::ClearTmpDirectories() {
  if (!tmp_dir_.empty()) {
    RecursivelyRemoveDirectory(tmp_dir_);
  }
}

void DbTester::SetUp() {
  char temp_dir_name_pattern[] = "/tmp/cf_unittest.XXXXXX";
  // temp_dir_name_pattern will be modified by mkdtemp call
  auto ptr = mkdtemp(temp_dir_name_pattern);
  tmp_dir_ = (!ptr ? "/tmp/cf_unittest/default_location" : ptr);
  for (int i = 1; i < kNGroups + 1; i++) {
    std::string subdir = tmp_dir_ + "/cf" + std::to_string(i);
    EnsureDirectoryExists(subdir);
    std::string group_name = GetRandomGroupName(8);
    group_fields_list_.emplace_back(group_name, subdir,
                                    android_host_out_ + "/bin");
  }
}

}  // namespace unittest
}  // namespace instance_db
}  // namespace cuttlefish
