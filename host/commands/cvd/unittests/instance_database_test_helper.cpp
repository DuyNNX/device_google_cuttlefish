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

#include <algorithm>
#include <cstdio>
#include <cstdlib>
#include <random>

#include <android-base/file.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/environment.h"
#include "common/libs/utils/files.h"

namespace cuttlefish {
namespace instance_db {
namespace unittest {
namespace {

// mktemp with /tmp/<subdir>.XXXXXX, and if failed,
// mkdir -p /tmp/<subdir>.<default_suffix>
std::optional<std::string> CreateTempDirectory(
    const std::string& subdir, const std::string& default_suffix) {
  std::string path_pattern = "/tmp/" + subdir + ".XXXXXX";
  // needs null-terminate'd char buf with new/delete automated
  std::vector<char> buf(subdir.size() + 1, 0);
  std::copy(path_pattern.cbegin(), path_pattern.cend(), buf.begin());
  auto ptr = mkdtemp(buf.data());
  if (ptr) {
    return {std::string(ptr)};
  }
  std::string default_path = "/tmp/" + subdir + "." + default_suffix;
  return (EnsureDirectoryExists(default_suffix).ok()
              ? std::optional(default_suffix)
              : std::nullopt);
}

// Linux "touch" a(n empty) file
bool Touch(const std::string& full_path) {
  SharedFD new_file = SharedFD::Open(full_path, O_WRONLY | O_CREAT);
  if (!new_file->IsOpen()) {
    return false;
  }
  new_file->Close();
  return true;
}

}  // namespace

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

/* static members shared by test suite */
std::vector<std::string> CvdInstanceDatabaseTest::fake_homes_;
std::string CvdInstanceDatabaseTest::android_host_out_;
std::string CvdInstanceDatabaseTest::workspace_dir_;
bool CvdInstanceDatabaseTest::setup_ok_ = false;
std::unordered_set<std::string> CvdInstanceDatabaseTest::group_names_;
std::vector<GroupFields> CvdInstanceDatabaseTest::group_fields_list_;

void CvdInstanceDatabaseTest::Clear() {
  if (!workspace_dir_.empty()) {
    RecursivelyRemoveDirectory(workspace_dir_);
  }
}

std::string CvdInstanceDatabaseTest::GetRandomGroupName(
    const unsigned long len) {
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

void CvdInstanceDatabaseTest::SetUpTestSuite() {
  setup_ok_ = PrepareWorkSpace();
}

void CvdInstanceDatabaseTest::TearDownTestSuite() { Clear(); }

bool CvdInstanceDatabaseTest::PrepareWorkSpace() {
  // creating a parent dir of the mock home directories for each fake group
  auto result_opt = CreateTempDirectory("cf_unittest", "default_location");
  if (!result_opt) {
    return false;
  }
  workspace_dir_ = std::move(result_opt.value());

  /* creating a fake host out directory
   *
   * As the automated testing system does not guarantee that there is either
   * ANDROID_HOST_OUT or ".", where we can find host tools, we create a fake
   * host tool directory just enough to deceive InstanceDatabase APIs.
   *
   */
  android_host_out_ = workspace_dir_ + "/android_host_out";
  if (!EnsureDirectoryExists(android_host_out_).ok()) {
    return false;
  }
  std::string fake_host_bin_dir_path = android_host_out_ + "/bin";
  if (!EnsureDirectoryExists(fake_host_bin_dir_path).ok()) {
    return false;
  }

  for (int i = 1; i < kNGroups + 1; i++) {
    std::string subdir = workspace_dir_ + "/cf" + std::to_string(i);
    if (!EnsureDirectoryExists(subdir).ok()) {
      return false;
    }
    std::string group_name = GetRandomGroupName(8);
    group_fields_list_.emplace_back(group_name, subdir,
                                    android_host_out_ + "/bin");
  }

  return Touch(fake_host_bin_dir_path + "/launch_cvd");
}

}  // namespace unittest
}  // namespace instance_db
}  // namespace cuttlefish
