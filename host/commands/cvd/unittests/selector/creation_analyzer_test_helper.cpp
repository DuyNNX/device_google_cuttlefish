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

#include "host/commands/cvd/unittests/selector/creation_analyzer_test_helper.h"

#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include <gtest/gtest.h>

namespace cuttlefish {
namespace selector {

using Envs = std::unordered_map<std::string, std::string>;
using Args = std::vector<std::string>;

struct OutputInfo {
  std::string home;
  std::string host_artifacts_path;  ///< e.g. out/host/linux-x86
  std::optional<std::string> group_name;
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

}  // namespace selector
}  // namespace cuttlefish
