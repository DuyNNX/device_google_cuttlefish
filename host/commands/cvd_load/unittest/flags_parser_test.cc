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
#include <fstream>
#include "host/commands/cvd/parser/load_configs_parser.h"

namespace cuttlefish {

namespace {
bool ParseJsonString(std::string& strjson, Json::Value& root) {
  Json::Reader reader;  //  Reader
  return reader.parse(strjson, root);
}
}  // namespace

TEST(FlagsParserTest, ParseEmptyFile) {
  const char* kEmptyText = R""""(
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
  std::string strjson(kEmptyText);
  bool isOk;
  isOk = ParseJsonString(strjson, json_configs);
  EXPECT_TRUE(isOk);
  isOk = ParseCvdConfigs(json_configs, serialized_data);
  EXPECT_TRUE(isOk);
}

}  // namespace cuttlefish