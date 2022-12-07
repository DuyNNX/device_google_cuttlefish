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

#include <iostream>

#include "host/commands/cvd/unittests/selector/client_separator_helper.h"

namespace std {

// For ASSERT_EQ(...) << vector<T>() or so
// GTEST namespace look up requires operator<< to be under namespace std
template <typename T>
static std::ostream& operator<<(std::ostream& out, const std::vector<T>& vec) {
  out << "{";
  if (vec.empty()) {
    out << "}";
    return out;
  }
  for (int i = 0; i < vec.size() - 1; i++) {
    out << vec.at(i) << ", ";
  }
  out << vec.back() << "}";
  return out;
}

template <typename T>
static std::ostream& operator<<(std::ostream& out,
                                const std::unordered_set<T>& set) {
  std::vector<T> v{set.begin(), set.end()};
  out << v;
  return out;
}

template <typename T>
static std::ostream& operator<<(std::ostream& out,
                                const std::optional<T>& opt) {
  if (!opt) {
    out << "std::nullopt";
    return out;
  }
  out << *opt;
  return out;
}

}  // namespace std

namespace cuttlefish {
namespace selector {
namespace {

using FlagSet = std::unordered_set<std::string>;
using SubcmdSet = std::unordered_set<std::string>;
using Args = std::vector<std::string>;

FlagSet boolean_flags{"clean"};
FlagSet value_flags{"group_name"};
SubcmdSet subcmd_set{"start"};

}  // namespace

TEST_P(SeparatorCvdOnlyTest, ExpectedPassTest) {
  auto separator_result =
      ArgumentsSeparator::Parse(flag_registration_, input_args_, " ");
  std::unique_ptr<ArgumentsSeparator> separator =
      (separator_result.ok() ? std::move(*separator_result) : nullptr);

  ASSERT_TRUE(separator != nullptr);
  ASSERT_EQ(separator->ProgPath(), prog_path_);
  ASSERT_TRUE(separator->CvdArgs().empty());
  ASSERT_EQ(separator->SubCmd(), std::nullopt);
  ASSERT_TRUE(separator->SubCmdArgs().empty());
}

INSTANTIATE_TEST_SUITE_P(ClientSpecificSeparator, SeparatorCvdOnlyTest,
                         testing::Values(SeparatorInputOutput{
                             .known_boolean_flags = boolean_flags,
                             .known_value_flags = value_flags,
                             .valid_subcmds = subcmd_set,
                             .input_args = "cvd",
                             .expected = {.is_ok = true, .prog_path = "cvd"}}));

TEST_P(SeparatorOkTest, ExpectedPassTest) {
  auto separator_result =
      ArgumentsSeparator::Parse(flag_registration_, input_args_, " ");
  std::unique_ptr<ArgumentsSeparator> separator =
      (separator_result.ok() ? std::move(*separator_result) : nullptr);
  const std::string error_msg =
      separator_result.ok() ? (input_args_ + " must fail but succeeded.")
                            : separator_result.error().Trace();

  ASSERT_EQ(separator_result.ok(), is_ok_) << error_msg;
  if (!separator_result.ok()) {
    return;
  }
  ASSERT_TRUE(separator != nullptr);
  ASSERT_EQ(separator->ProgPath(), prog_path_);
  ASSERT_EQ(separator->CvdArgs(), cvd_args_);
  ASSERT_EQ(separator->SubCmd(), sub_cmd_);
  ASSERT_EQ(separator->SubCmdArgs(), sub_cmd_args_);
}

INSTANTIATE_TEST_SUITE_P(
    ClientSpecificSeparator, SeparatorOkTest,
    testing::Values(
        SeparatorInputOutput{
            .known_boolean_flags = boolean_flags,
            .known_value_flags = value_flags,
            .valid_subcmds = subcmd_set,
            .input_args = "cvd --clean=false --group_name start start --daemon",
            .expected = {.is_ok = true,
                         .prog_path = "cvd",
                         .cvd_args = Args{"--noclean", "--group_name", "start"},
                         .sub_cmd = "start",
                         .sub_cmd_args = Args{"--daemon"}}},
        SeparatorInputOutput{
            .known_boolean_flags = boolean_flags,
            .known_value_flags = value_flags,
            .valid_subcmds = subcmd_set,
            .input_args = "cvd --group_name start --clean start --daemon",
            .expected = {.is_ok = true,
                         .prog_path = "cvd",
                         .cvd_args = Args{"--group_name", "start", "--clean"},
                         .sub_cmd = "start",
                         .sub_cmd_args = Args{"--daemon"}}},
        SeparatorInputOutput{
            .known_boolean_flags = boolean_flags,
            .known_value_flags = value_flags,
            .valid_subcmds = subcmd_set,
            .input_args = "cvd --group_name start --help -clean start --daemon",
            .expected = {
                .is_ok = true,
                .prog_path = "cvd",
                .cvd_args = Args{"--group_name", "start", "--help", "--clean"},
                .sub_cmd = "start",
                .sub_cmd_args = Args{"--daemon"}}}));

TEST_P(SeparatorNotOkTest, ExpectedFailTest) {
  auto separator_result =
      ArgumentsSeparator::Parse(flag_registration_, input_args_, " ");
  std::unique_ptr<ArgumentsSeparator> separator =
      (separator_result.ok() ? std::move(*separator_result) : nullptr);

  ASSERT_TRUE(separator == nullptr)
      << input_args_ << " was expected to fail but succeeded : "
      << "prog_path   : " << separator->ProgPath()
      << "cvd_args    : " << separator->CvdArgs()
      << "subcmd      : " << separator->SubCmd()
      << "subcmd_args : " << separator->SubCmdArgs();
}

INSTANTIATE_TEST_SUITE_P(
    ClientSpecificSeparator, SeparatorNotOkTest,
    testing::Values(
        SeparatorInputOutput{
            .known_boolean_flags = boolean_flags,
            .known_value_flags = value_flags,
            .valid_subcmds = subcmd_set,
            .input_args =
                "cvd --clean=false --group_name start invalid_subcmd --daemon"},
        SeparatorInputOutput{
            .known_boolean_flags = boolean_flags,
            .known_value_flags = value_flags,
            .valid_subcmds = subcmd_set,
            .input_args = "cvd --group_name start --clean --unregistered_flag"},
        SeparatorInputOutput{.known_boolean_flags = boolean_flags,
                             .known_value_flags = value_flags,
                             .valid_subcmds = subcmd_set,
                             .input_args = "cvd --unregistered-flag"}));

}  // namespace selector
}  // namespace cuttlefish
