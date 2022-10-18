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

#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <android-base/strings.h>
#include <gtest/gtest.h>

#include "host/commands/cvd/selector/creation_analyzer.h"
#include "host/commands/cvd/selector/instance_database_utils.h"
#include "host/commands/cvd/selector/selector_cmdline_parser.h"
#include "host/commands/cvd/selector/selector_option_parser_utils.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace selector {

using Envs = std::unordered_map<std::string, std::string>;
using Args = std::vector<std::string>;

template <typename T>
static std::ostream& operator<<(std::ostream& out, const std::vector<T>& v) {
  out << "{";
  if (v.empty()) {
    out << "}";
    return out;
  }
  for (int i = 0; i < v.size() - 1; i++) {
    out << v[i] << ", ";
  }
  out << v.back() << "}";
  return out;
}

template <typename T>
static std::ostream& operator<<(std::ostream& out,
                                const std::unordered_set<T>& v) {
  out << std::vector<T>(v.begin(), v.end());
  return out;
}

template <typename K, typename V>
static std::ostream& operator<<(std::ostream& out,
                                const std::unordered_map<K, V>& m) {
  out << "{\n";
  for (const auto& [key, value] : m) {
    out << " [" << key << ": " << value << "]\n";
  }
  out << "}";
  return out;
}

template <typename T>
static std::ostream& operator<<(std::ostream& out, const std::optional<T>& v) {
  if (!v) {
    out << "std::nullopt";
  } else {
    out << v.value();
  }
  return out;
}

namespace {

struct OutputInfo {
  std::string home;
  std::string host_artifacts_path;  ///< e.g. out/host/linux-x86
  std::string group_name;
  std::vector<unsigned> instances;
  std::vector<std::string> args;
  std::unordered_map<std::string, std::string> envs;
};

struct Expected {
  OutputInfo output;
  bool is_success;
};

struct InputOutput {
  // inputs
  std::string selector_args;
  std::string cmd_args;
  Envs envs;

  // output
  Expected expected_output;
};

}  // namespace

class OkTest : public testing::TestWithParam<InputOutput> {
 protected:
  OkTest() { Init(); }
  void Init() {
    auto [selector_args, cmd_args, envs, expected] = GetParam();
    selector_args_ = android::base::Tokenize(selector_args, " ");
    cmd_args_ = android::base::Tokenize(cmd_args, " ");
    envs_ = std::move(envs);
    expected_output_ = expected.output;
    expected_success_ = expected.is_success;
    std::optional<ucred> credential =
        ucred{.pid = getpid(), .uid = getuid(), .gid = getgid()};

    auto new_analyzer =
        new CreationAnalyzer(cmd_args_, envs_, selector_args_, credential,
                             instance_lock_file_manager_);
    analyzer_ = std::unique_ptr<CreationAnalyzer>(new_analyzer);
  }

  std::vector<std::string> selector_args_;
  std::vector<std::string> cmd_args_;
  std::unordered_map<std::string, std::string> envs_;
  std::optional<OutputInfo> expected_output_;
  bool expected_success_;
  std::unique_ptr<CreationAnalyzer> analyzer_;
  InstanceLockFileManager instance_lock_file_manager_;
};

TEST_P(OkTest, Ok) {
  if (!analyzer_) {
    // we aren't testing new/delete
    GTEST_SKIP() << "Analyzer memory allocation failed.";
  }
  auto result = analyzer_->Analyze();

  ASSERT_TRUE(result.ok()) << result.error().Trace();
}

INSTANTIATE_TEST_SUITE_P(
    CvdCreationInfo, OkTest,
    testing::Values(InputOutput{
        .cmd_args = "cvd start --daemon",
        .selector_args = "--device_name=cvd-1",
        .envs = Envs{{"ANDROID_HOST_OUT", "/home/user/download"},
                     {"HOME", "/home/user"}},
        .expected_output = Expected{
            .output = OutputInfo{.home = "/home/user",
                                 .host_artifacts_path = "/home/user/download",
                                 .group_name = GenDefaultGroupName(),
                                 .instances = {1},
                                 .args = Args{"cvd", "start", "--daemon"},
                                 .envs = Envs{{"ANDROID_HOST_OUT",
                                               "/home/user/download"},
                                              {"HOME", "/home/user"}}},
            .is_success = true}}));

}  // namespace selector
}  // namespace cuttlefish
