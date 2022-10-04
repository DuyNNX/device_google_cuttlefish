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

#include <android-base/strings.h>
#include <gtest/gtest.h>

#include "host/commands/cvd/selector/selector_cmdline_parser.h"
#include "host/commands/cvd/selector/selector_cvd_flags.h"

using Args = std::vector<std::string>;
using ArgsSet = std::unordered_set<std::string>;

void SingleRun(const Args& args, const Args& pre_ref, const Args& selector_ref,
               const Args& after_ref) {
  auto result = cuttlefish::cvd::selector::SeparateArguments(args);
  ASSERT_TRUE(result.ok());
  auto [pre, selector, after] = *result;
  ASSERT_EQ(pre, pre_ref);
  ASSERT_EQ(selector, selector_ref);
  ASSERT_EQ(after, after_ref);
}

TEST(CvdSelectorCmdlineTest, BlanksInSelectorOptions) {
  std::vector<std::string> args_strings = {
      "cvd [--name=start --instance_id 7 ] --nohelp --daemon=no",
      "cvd [ --name=start --instance_id 7] --nohelp --daemon=no",
      "cvd [--name=start --instance_id 7] --nohelp --daemon=no",
      "cvd [ --name=start --instance_id 7 ] --nohelp --daemon=no"};

  std::vector<Args> args_list;
  for (const auto& args_string : args_strings) {
    auto tokens = android::base::Tokenize(args_string, " ");
    args_list.emplace_back(std::move(tokens));
  }

  Args pre_ref{"cvd"};
  Args selector_ref{"--name=start", "--instance_id", "7"};
  Args after_ref{"--nohelp", "--daemon=no"};

  for (const auto& args : args_list) {
    SingleRun(args, pre_ref, selector_ref, after_ref);
  }
}

TEST(CvdSelectorCmdlineTest, NoSelectorOption) {
  std::vector<Args> args_list = {{"cvd", "[]", "--nohelp", "--daemon=no"},
                                 {"cvd", "[", "]", "--nohelp", "--daemon=no"}};
  Args pre_ref{"cvd"};
  Args selector_ref;
  Args after_ref{"--nohelp", "--daemon=no"};

  for (const auto& args : args_list) {
    SingleRun(args, pre_ref, selector_ref, after_ref);
  }

  SingleRun({"cvd", "--nohelp", "--daemon=no"},
            {"cvd", "--nohelp", "--daemon=no"}, {}, {});
}

TEST(CvdSelectorCmdlineTest, NoOption) {
  Args args{"cvd"};
  Args pre_ref{"cvd"};
  Args selector_ref;
  Args after_ref;
  SingleRun(args, pre_ref, selector_ref, after_ref);
}

TEST(CvdSelectorCmdlineTest, NoProgramPath) {
  std::vector<std::string> args_strings = {
      "[--name=start --instance_id 7 ] --nohelp --daemon=no",
      "[ --name=start --instance_id 7] --nohelp --daemon=no",
      "[--name=start --instance_id 7] --nohelp --daemon=no",
      "[ --name=start --instance_id 7 ] --nohelp --daemon=no"};

  std::vector<Args> args_list;
  for (const auto& args_string : args_strings) {
    auto tokens = android::base::Tokenize(args_string, " ");
    args_list.emplace_back(std::move(tokens));
  }

  Args pre_ref;
  Args selector_ref{"--name=start", "--instance_id", "7"};
  Args after_ref{"--nohelp", "--daemon=no"};

  for (const auto& args : args_list) {
    SingleRun(args, pre_ref, selector_ref, after_ref);
  }
}

struct FlagParserReport {
  // if name does not exist, nullopt
  bool has_valid_name;
  std::string name;
  ArgsSet substring_queries;
};

bool operator==(const FlagParserReport& src, const FlagParserReport& dst) {
  return src.has_valid_name == dst.has_valid_name && src.name == dst.name &&
         src.substring_queries == dst.substring_queries;
}

struct Pair {
  std::vector<std::string> input_args;
  FlagParserReport expected_output;
};

TEST(CvdSelectorFlagTest, SelectorFlagsValid) {
  // std::pair<input, expected output>
  using Pair = std::pair<Args, FlagParserReport>;

  std::vector<Pair> opt_pairs;
  opt_pairs.emplace_back(Args{"--name", "ValidGroupName"},
                         FlagParserReport{.has_valid_name = true,
                                          .name = "ValidGroupName",
                                          .substring_queries = ArgsSet{}});
  opt_pairs.emplace_back(
      // per-instance name can start with [0-9]
      Args{"--name", "13ValidPerInstanceName"},
      FlagParserReport{.has_valid_name = true,
                       .name = "13ValidPerInstanceName",
                       .substring_queries = ArgsSet{}});
  opt_pairs.emplace_back(
      // per-instance name can start with [0-9]
      Args{"-name", "valid_device_name-9"},
      FlagParserReport{.has_valid_name = true,
                       .name = "valid_device_name-9",
                       .substring_queries = ArgsSet{}});

  opt_pairs.emplace_back(
      Args{},
      FlagParserReport{
          .has_valid_name = false, .name = "", .substring_queries = ArgsSet{}});
  opt_pairs.emplace_back(Args{"--name=cvd-8", "?hello", "?phone,,94832"},
                         FlagParserReport{.has_valid_name = true,
                                          .name = "cvd-8",
                                          .substring_queries = ArgsSet{
                                              "hello", "phone", "94832"}});
  opt_pairs.emplace_back(Args{"?hello", "?phone,,94832", "--name", "cvd-8"},
                         FlagParserReport{.has_valid_name = true,
                                          .name = "cvd-8",
                                          .substring_queries = ArgsSet{
                                              "hello", "phone", "94832"}});
  opt_pairs.emplace_back(Args{"?hi", "--name=cvd-3"},
                         FlagParserReport{.has_valid_name = true,
                                          .name = "cvd-3",
                                          .substring_queries = ArgsSet{"hi"}});

  for (const auto& [args, expected_output] : opt_pairs) {
    cuttlefish::cvd::selector::SelectorFlagsParser flag_parser(args);
    ASSERT_TRUE(flag_parser.Parse().ok());
    FlagParserReport output{
        .has_valid_name = flag_parser.HasName(),
        .name = (flag_parser.HasName() ? flag_parser.Name() : ""),
        .substring_queries = flag_parser.SubstringQueries()};
    ASSERT_EQ(output, expected_output);
  }
}

TEST(CvdSelectorFlagTest, SelectorFlagsInvalidArgs) {
  // std::pair<input, expected output>
  using Pair = std::pair<Args, FlagParserReport>;

  std::vector<Pair> opt_pairs;
  opt_pairs.emplace_back(
      // not supported option
      Args{"--not-supported-option"},
      FlagParserReport{
          .has_valid_name = false, .name = "", .substring_queries = ArgsSet{}});
  opt_pairs.emplace_back(
      // invalid name argument
      Args{"--name", "?missing,name"},
      FlagParserReport{.has_valid_name = false,
                       .name = "",
                       .substring_queries = ArgsSet{"does not matter."}});
  opt_pairs.emplace_back(
      // name argument is missing
      Args{"--name", "%IllegalName"},
      FlagParserReport{
          .has_valid_name = false, .name = "", .substring_queries = ArgsSet{}});

  for (const auto& [args, expected_output] : opt_pairs) {
    cuttlefish::cvd::selector::SelectorFlagsParser flag_parser(args);
    ASSERT_FALSE(flag_parser.Parse().ok());
    ASSERT_EQ(flag_parser.HasName(), expected_output.has_valid_name);
    ASSERT_EQ(flag_parser.Name(), expected_output.name);
  }
}
