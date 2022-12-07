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

#include <optional>
#include <string>
#include <unordered_set>
#include <vector>

#include <gtest/gtest.h>

#include "host/commands/cvd/selector/arguments_separator.h"

namespace cuttlefish {
namespace selector {

using FlagsRegistration = ArgumentsSeparator::FlagsRegistration;

struct SeparatorInputOutput {
  // inputs
  std::unordered_set<std::string> known_boolean_flags;
  std::unordered_set<std::string> known_value_flags;
  std::unordered_set<std::string> valid_subcmds;
  std::string input_args;

  // expected outputs
  struct ExpectedOutput {
    bool is_ok;
    std::string prog_path;
    std::vector<std::string> cvd_args;
    std::optional<std::string> sub_cmd;
    std::vector<std::string> sub_cmd_args;
  } expected;
};

class SeparatorTestBase : public testing::TestWithParam<SeparatorInputOutput> {
 protected:
  SeparatorTestBase();
  void Init();

  // input
  FlagsRegistration flag_registration_;
  std::string input_args_;

  // expected
  bool is_ok_;
  std::string prog_path_;
  std::vector<std::string> cvd_args_;
  std::optional<std::string> sub_cmd_;
  std::vector<std::string> sub_cmd_args_;
};

class SeparatorCvdOnlyTest : public SeparatorTestBase {};
class SeparatorOkTest : public SeparatorTestBase {};
class SeparatorNotOkTest : public SeparatorTestBase {};

}  // namespace selector
}  // namespace cuttlefish
