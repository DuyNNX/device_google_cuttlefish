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

#include <string>
#include <vector>

#include <android-base/strings.h>
#include <gtest/gtest.h>

#include "host/commands/cvd/selector/selector_cmdline_parser.h"

namespace cuttlefish {
namespace selector {

using Args = std::vector<std::string>;

class CvdSelectorSeparateArgsTest : public testing::TestWithParam<Args> {
 protected:
  Args ReferenceBeforeSelectorOpts() { return Args{"cvd"}; }
  Args ReferenceSelectorOpts() {
    return Args{"--name=start", "--instance_id", "7"};
  }
  Args ReferenceAfterSelectorOpts() { return Args{"--nohelp", "--daemon=no"}; }
};

TEST_P(CvdSelectorSeparateArgsTest, DifferentBrackets) {
  auto args = GetParam();

  auto result = SeparateArguments(args);

  ASSERT_TRUE(result.ok());
  auto& [pre, selector, post] = *result;
  ASSERT_EQ(pre, ReferenceBeforeSelectorOpts());
  ASSERT_EQ(selector, ReferenceSelectorOpts());
  ASSERT_EQ(post, ReferenceAfterSelectorOpts());
}

INSTANTIATE_TEST_SUITE_P(
    SeparateArgsBrackets, CvdSelectorSeparateArgsTest,
    testing::Values(
        android::base::Tokenize(
            "cvd [--name=start --instance_id 7] --nohelp --daemon=no", " "),
        android::base::Tokenize(
            "cvd [ --name=start --instance_id 7] --nohelp --daemon=no", " "),
        android::base::Tokenize(
            "cvd [--name=start --instance_id 7 ] --nohelp --daemon=no", " "),
        android::base::Tokenize(
            "cvd [ --name=start --instance_id 7 ] --nohelp --daemon=no", " ")));

class CvdSelectorSeparateArgsNoSelectOptionTest
    : public testing::TestWithParam<Args> {};

TEST_P(CvdSelectorSeparateArgsNoSelectOptionTest, NoSelectorOption) {
  auto args = GetParam();

  auto result = SeparateArguments(args);

  ASSERT_TRUE(result.ok());
  auto& [pre, selector, post] = *result;
  ASSERT_TRUE(selector.empty());
}

INSTANTIATE_TEST_SUITE_P(
    SeparateArgsNoSelector, CvdSelectorSeparateArgsNoSelectOptionTest,
    testing::Values(Args{"cvd", "[]", "--nohelp", "--daemon=no"},
                    Args{"cvd", "[", "]", "--nohelp", "--daemon=no"},
                    Args{"cvd", "--help"}));

TEST(CvdSelectorSeparateArgsNoProgOptionTest, NoProgramPath) {
  Args args = android::base::Tokenize(
      "[--name=start --instance_id 7 ] --nohelp --daemon=no", " ");

  auto result = SeparateArguments(args);

  ASSERT_TRUE(result.ok());
  ASSERT_TRUE(result->before_selector_opts.empty());
}

TEST(CvdSelectorSeparateArgsNoOptionTest, NoOptionAtAll) {
  Args args{"cvd"};

  auto result = SeparateArguments(args);

  ASSERT_TRUE(result.ok());
  ASSERT_FALSE(result->before_selector_opts.empty());
  ASSERT_EQ(result->before_selector_opts.front(), "cvd");
  ASSERT_TRUE(result->selector_specific.empty());
  ASSERT_TRUE(result->after_selector_opts.empty());
}

}  // namespace selector
}  // namespace cuttlefish
