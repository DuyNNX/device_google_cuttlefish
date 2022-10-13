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

#include <array>
#include <memory>
#include <optional>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

#include <android-base/strings.h>
#include <gtest/gtest.h>

#include "host/commands/cvd/selector/selector_cmdline_parser.h"
#include "host/commands/cvd/selector/selector_option_parser_utils.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace selector {

using Envs = std::unordered_map<std::string, std::string>;

struct ExpectedOutput {
  std::optional<std::vector<std::string>> names;
  std::optional<std::string> group_name;
  std::optional<std::vector<std::string>> per_instance_names;
};

struct InputOutput {
  std::string input;
  ExpectedOutput expected;
};

class CvdSelectorParserNamesTest : public testing::TestWithParam<InputOutput> {
 protected:
  CvdSelectorParserNamesTest() { Init(); }
  void Init() {
    auto [input, expected_output] = GetParam();
    selector_args_ = android::base::Tokenize(input, " ");
    expected_output_ = std::move(expected_output);
    parser_ = std::make_unique<SelectorFlagsParser>(selector_args_, Envs{});
  }

  std::vector<std::string> selector_args_;
  ExpectedOutput expected_output_;
  std::unique_ptr<SelectorFlagsParser> parser_;
};

TEST_P(CvdSelectorParserNamesTest, ValidInputs) {
  if (!parser_) {
    // we aren't testing new/delete
    GTEST_SKIP() << "Memory allocation failed";
  }

  ASSERT_TRUE(parser_->ParseOptions().ok());
}

/**
 * Note that invalid inputs must be tested at the InstanceDatabase level
 */
TEST_P(CvdSelectorParserNamesTest, FieldsNoSubstring) {
  if (!parser_) {
    // we aren't testing new/delete
    GTEST_SKIP() << "Memory allocation failed";
  }
  if (!parser_->ParseOptions().ok()) {
    // this is not what we see with this test
    GTEST_SKIP() << "ParseOptions().ok() was tested in another test.";
  }

  ASSERT_EQ(parser_->Names(), expected_output_.names);
  ASSERT_EQ(parser_->GroupName(), expected_output_.group_name);
  ASSERT_EQ(parser_->PerInstanceNames(), expected_output_.per_instance_names);
}

INSTANTIATE_TEST_SUITE_P(
    CvdParser, CvdSelectorParserNamesTest,
    testing::Values(
        InputOutput{
            .input = "--name=cvd,cf",
            .expected =
                ExpectedOutput{.names = std::vector<std::string>{"cvd", "cf"}}},
        InputOutput{.input = "--name=cf-09,cf-tv",
                    .expected = ExpectedOutput{.group_name = "cf",
                                               .per_instance_names =
                                                   std::vector<std::string>{
                                                       "09", "tv"}}},
        InputOutput{
            .input = "--device_name cf-09",
            .expected = ExpectedOutput{.group_name = "cf",
                                       .per_instance_names =
                                           std::vector<std::string>{"09"}}},
        InputOutput{.input = "--device_name my_cool-phone,my_cool-tv",
                    .expected = ExpectedOutput{.group_name = "my_cool",
                                               .per_instance_names =
                                                   std::vector<std::string>{
                                                       "phone", "tv"}}},
        InputOutput{
            .input = "--group_name=my_cool --instance_name=phone",
            .expected = ExpectedOutput{.group_name = "my_cool",
                                       .per_instance_names =
                                           std::vector<std::string>{"phone"}}},
        InputOutput{.input = "--group_name=my_cool --instance_name=phone,tv",
                    .expected = ExpectedOutput{.group_name = "my_cool",
                                               .per_instance_names =
                                                   std::vector<std::string>{
                                                       "phone", "tv"}}},
        InputOutput{
            .input = "--group_name=my_cool",
            .expected =
                ExpectedOutput{
                    .group_name = "my_cool",
                }},
        // this is ill-formed for cvd start but acceptable
        // for the rest
        InputOutput{
            .input = "--instance_name=my_cool",
            .expected = ExpectedOutput{
                .per_instance_names = std::vector<std::string>{"my_cool"}}}));

class CvdSelectorParserInvalidNamesTest
    : public testing::TestWithParam<std::string> {
 protected:
  CvdSelectorParserInvalidNamesTest() {
    auto input = GetParam();
    auto selector_args = android::base::Tokenize(input, " ");
    parser_ = std::make_unique<SelectorFlagsParser>(selector_args, Envs{});
  }
  std::unique_ptr<SelectorFlagsParser> parser_;
};

TEST_P(CvdSelectorParserInvalidNamesTest, InvalidInputs) {
  if (!parser_) {
    // we aren't testing new/delete
    GTEST_SKIP() << "Memory allocation failed";
  }

  auto result = parser_->ParseOptions();

  ASSERT_FALSE(parser_->ParseOptions().ok()) << result.error().Trace();
}

INSTANTIATE_TEST_SUITE_P(
    CvdParser2, CvdSelectorParserInvalidNamesTest,
    testing::Values("--name", "--name=?34", "--device_name=abcd",
                    "--group_name=3ab", "--name=x --device_name=y",
                    "--name=x --group_name=cf",
                    "--device_name=z --instance_name=p", "--instance_name=*79a",
                    "--device_name=abcd-e,xyz-f", "--device_name=xyz-e,xyz-e"));

struct SubstringTestInput {
  std::string input_args;
  bool expected;
};

class CvdSelectorParserSubstringTest
    : public testing::TestWithParam<SubstringTestInput> {
 protected:
  CvdSelectorParserSubstringTest() {
    auto [input, expected] = GetParam();
    auto selector_args = android::base::Tokenize(input, " ");
    parser_ = std::make_unique<SelectorFlagsParser>(selector_args, Envs{});
    expected_result_ = expected;
  }
  bool expected_result_;
  std::unique_ptr<SelectorFlagsParser> parser_;
};

TEST_P(CvdSelectorParserSubstringTest, Substring) {
  if (!parser_) {
    // we aren't testing new/delete
    GTEST_SKIP() << "Memory allocation failed";
  }

  auto result = parser_->ParseOptions();

  ASSERT_EQ(result.ok(), expected_result_);
}

INSTANTIATE_TEST_SUITE_P(
    CvdParser3, CvdSelectorParserSubstringTest,
    testing::Values(SubstringTestInput{"--name cvd", true},
                    SubstringTestInput{"--name cvd ?cv", true},
                    SubstringTestInput{"--name cvd ?c ?v", true},
                    SubstringTestInput{"--name cvd ?c,v,d", true},
                    SubstringTestInput{"--name cvd ?c ?v,d", true},
                    SubstringTestInput{"--name cvd c", false},
                    SubstringTestInput{"--name cvd c ?v,,d", false}));

struct InstanceIdTestInput {
  std::string input_args;
  std::optional<std::string> cuttlefish_instance;
  std::unordered_set<unsigned> expected_ids;
  bool expected_result;
};

class CvdSelectorParserInstanceIdTest
    : public testing::TestWithParam<InstanceIdTestInput> {
 protected:
  CvdSelectorParserInstanceIdTest() {
    auto [input, cuttlefish_instance, ids, result] = GetParam();
    auto selector_args = android::base::Tokenize(input, " ");
    if (cuttlefish_instance) {
      envs_[kCuttlefishInstanceEnvVarName] = cuttlefish_instance.value();
    }
    parser_ = std::make_unique<SelectorFlagsParser>(selector_args, envs_);
    expected_result_ = result;
    expected_ids_ = std::move(ids);
  }
  bool expected_result_;
  std::unordered_set<unsigned> expected_ids_;
  std::unordered_map<std::string, std::string> envs_;
  std::unique_ptr<SelectorFlagsParser> parser_;
};

static std::array kInstanceIdInputs{
    InstanceIdTestInput{.input_args = "",
                        .cuttlefish_instance = std::nullopt,
                        .expected_ids = std::unordered_set<unsigned>{},
                        .expected_result = true},
    InstanceIdTestInput{.input_args = "--name cvd",
                        .cuttlefish_instance = std::nullopt,
                        .expected_ids = std::unordered_set<unsigned>{},
                        .expected_result = true},
    InstanceIdTestInput{.input_args = "--name cvd",
                        .cuttlefish_instance = "8",
                        .expected_ids = std::unordered_set<unsigned>{8},
                        .expected_result = true}};

TEST_P(CvdSelectorParserInstanceIdTest, InstanceIdCalculation) {
  if (!parser_) {
    // we aren't testing new/delete
    GTEST_SKIP() << "Memory allocation failed";
  }

  auto result = parser_->ParseOptions();
  const auto& ids = parser_->InstanceIds();

  ASSERT_EQ(result.ok(), expected_result_);
  if (!expected_result_) {
    return;
  }
  ASSERT_EQ(ids, expected_ids_);
}

INSTANTIATE_TEST_SUITE_P(CvdParser4, CvdSelectorParserInstanceIdTest,
                         testing::Values(kInstanceIdInputs[0],
                                         kInstanceIdInputs[1],
                                         kInstanceIdInputs[2]));

}  // namespace selector
}  // namespace cuttlefish
