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

#include <android-base/strings.h>

namespace cuttlefish {
namespace selector {

CreationInfoGenTest::CreationInfoGenTest() { Init(); }
void CreationInfoGenTest::Init() {
  auto [selector_args, cmd_args, envs, expected] = GetParam();
  selector_args_ = android::base::Tokenize(selector_args, " ");
  cmd_args_ = android::base::Tokenize(cmd_args, " ");
  envs_ = std::move(envs);
  expected_output_ = expected.output;
  expected_success_ = expected.is_success;
  credential_ = ucred{.pid = getpid(), .uid = getuid(), .gid = getgid()};
}

}  // namespace selector
}  // namespace cuttlefish
