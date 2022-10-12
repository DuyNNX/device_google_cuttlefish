/*
 * Copyright (C) 2015-2022 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <android-base/file.h>
#include <gtest/gtest.h>
#include <algorithm>
#include <fstream>
#include <iostream>
#include "host/commands/cvd/parser/load_configs_parser.h"

namespace cuttlefish {

namespace {
bool ParseJsonString(std::string& strjson, Json::Value& root) {
  Json::Reader reader;  //  Reader
  return reader.parse(strjson, root);
}

bool FindConfig(const std::vector<std::string>& vec,
                const std::string& element) {
  auto it = find(vec.begin(), vec.end(), element);
  if (it != vec.end()) {
    return true;
  }
  return false;
}
}  // namespace

TEST(FlagsParserTest, ParseInvalidJson) {
  const char* test_string = R""""(
    instances=50;
  )"""";

  std::vector<std::string> serialized_data;
  Json::Value json_configs;
  std::string strjson(test_string);
  bool isOk;
  isOk = ParseJsonString(strjson, json_configs);
  EXPECT_FALSE(isOk);
}

TEST(FlagsParserTest, ParseJsonWithSpellingError) {
  const char* test_string = R""""(
{
    "Insta" :
    [
        {
        }
    ]
}
  )"""";

  std::vector<std::string> serialized_data;
  Json::Value json_configs;
  std::string strjson(test_string);
  bool isOk;
  isOk = ParseJsonString(strjson, json_configs);
  EXPECT_TRUE(isOk);
  isOk = ParseCvdConfigs(json_configs, serialized_data);
  EXPECT_FALSE(isOk);
}

TEST(FlagsParserTest, ParseBasicJsonSingleInstances) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
        }
    ]
}
  )"""";

  std::vector<std::string> serialized_data;
  Json::Value json_configs;
  std::string strjson(test_string);
  bool isOk;
  isOk = ParseJsonString(strjson, json_configs);
  EXPECT_TRUE(isOk);
  isOk = ParseCvdConfigs(json_configs, serialized_data);
  EXPECT_TRUE(isOk);
  isOk = FindConfig(serialized_data, "--num_instances=1");
  EXPECT_TRUE(isOk);
}

TEST(FlagsParserTest, ParseBasicJsonTwoInstances) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
        },
        {

        }
    ]
}
  )"""";

  std::vector<std::string> serialized_data;
  Json::Value json_configs;
  std::string strjson(test_string);
  bool isOk;
  isOk = ParseJsonString(strjson, json_configs);
  EXPECT_TRUE(isOk);
  isOk = ParseCvdConfigs(json_configs, serialized_data);
  EXPECT_TRUE(isOk);
  isOk = FindConfig(serialized_data, "--num_instances=2");
  EXPECT_TRUE(isOk);
}

TEST(FlagsParserTest, ParseTwoInstancesCpuFlag) {
  const char* test_string = R""""(
{
    "instances" :
    [
        {
            "vm": {
                "cpus": 2
            }
        },
        {
            "vm": {
                "cpus": 4
            }
        }
    ]
}
  )"""";

  std::vector<std::string> serialized_data;
  Json::Value json_configs;
  std::string strjson(test_string);
  bool isOk;
  isOk = ParseJsonString(strjson, json_configs);
  EXPECT_TRUE(isOk);
  isOk = ParseCvdConfigs(json_configs, serialized_data);
  EXPECT_TRUE(isOk);
  isOk = FindConfig(serialized_data, "--cpus=2,4");
  EXPECT_TRUE(isOk);
}

}  // namespace cuttlefish