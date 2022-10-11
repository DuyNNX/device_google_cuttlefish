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

#include <memory>
#include <optional>
#include <string>
#include <vector>

#include <android-base/strings.h>
#include <gtest/gtest.h>

#include "host/commands/cvd/selector/selector_cvd_flags.h"

namespace cuttlefish {
namespace selector {
namespace {

struct ExpectedOutput {
  std::optional<std::string> name;
  std::optional<std::string> group_name;
  std::optional<std::string> per_instance_name;
};

struct InputOutput {
  std::string input;
  ExpectedOutput expected;
};

}  // namespace

class CvdSelectorParserNamesTest : public testing::TestWithParam<InputOutput> {
 protected:
  CvdSelectorParserNamesTest() { Init(); }
  void Init() {
    auto [input, expected_output] = GetParam();
    selector_args_ = android::base::Tokenize(input, " ");
    expected_output_ = std::move(expected_output);
    parser_ = std::make_unique<SelectorFlagsParser>(selector_args_);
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
  ASSERT_TRUE(parser_->Parse().ok());
}

/**
 * Note that invalid inputs must be tested at the InstanceDatabase level
 */
TEST_P(CvdSelectorParserNamesTest, FieldsNoSubstring) {
  if (!parser_) {
    // we aren't testing new/delete
    GTEST_SKIP() << "Memory allocation failed";
  }
  if (!parser_->Parse().ok()) {
    // this is not what we see with this test
    GTEST_SKIP() << "Parse().ok() was tested in another test.";
  }

  ASSERT_EQ(parser_->Name(), expected_output_.name);
  ASSERT_EQ(parser_->GroupName(), expected_output_.group_name);
  ASSERT_EQ(parser_->PerInstanceName(), expected_output_.per_instance_name);
}

INSTANTIATE_TEST_SUITE_P(
    CvdParser, CvdSelectorParserNamesTest,
    testing::Values(
        InputOutput{.input = "--name=cvd",
                    .expected = ExpectedOutput{.name = "cvd"}},
        InputOutput{.input = "--device_name cf-09",
                    .expected = ExpectedOutput{.group_name = "cf",
                                               .per_instance_name = "09"}},
        InputOutput{.input = "--device_name my_cool-phone",
                    .expected = ExpectedOutput{.group_name = "my_cool",
                                               .per_instance_name = "phone"}},
        InputOutput{.input = "--group_name=my_cool --instance_name=phone",
                    .expected = ExpectedOutput{.group_name = "my_cool",
                                               .per_instance_name = "phone"}},
        InputOutput{.input = "--group_name=my_cool",
                    .expected =
                        ExpectedOutput{
                            .group_name = "my_cool",
                        }},
        // this is ill-formed for cvd start but acceptable
        // for the rest
        InputOutput{
            .input = "--instance_name=my_cool",
            .expected = ExpectedOutput{.per_instance_name = "my_cool"}}));

class CvdSelectorParserInvalidNamesTest
    : public testing::TestWithParam<std::string> {
 protected:
  CvdSelectorParserInvalidNamesTest() {
    auto input = GetParam();
    auto selector_args = android::base::Tokenize(input, " ");
    parser_ = std::make_unique<SelectorFlagsParser>(selector_args);
  }
  std::unique_ptr<SelectorFlagsParser> parser_;
};

TEST_P(CvdSelectorParserInvalidNamesTest, InvalidInputs) {
  if (!parser_) {
    // we aren't testing new/delete
    GTEST_SKIP() << "Memory allocation failed";
  }

  auto result = parser_->Parse();
  ASSERT_FALSE(parser_->Parse().ok()) << result.error().Trace();
}

INSTANTIATE_TEST_SUITE_P(CvdParser2, CvdSelectorParserInvalidNamesTest,
                         testing::Values("--name", "--name=?34",
                                         "--device_name=abcd",
                                         "--group_name=3ab",
                                         "--name=x --device_name=y",
                                         "--name=x --group_name=cf",
                                         "--device_name=z --instance_name=p",
                                         "--instance_name=*79a"));

}  // namespace selector
}  // namespace cuttlefish
