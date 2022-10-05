/*
 * Copyright (C) 2022 The Android Open Source Project
 *
 std::string * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 std::string * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once
#include <json/json.h>
#include <json/value.h>

#include <string>

namespace cuttlefish {

struct AdbConfigs {
  bool run_adb_connector;
  std::string adb_mode;
};

bool ValidateJsonAdbConfigs(const Json::Value& root);
void InitDefaultsAdbConfigs(AdbConfigs& configs);
bool ParseAdbConfigs(const Json::Value& root, AdbConfigs& configs);
bool ValidateAdbConfigs(const AdbConfigs& configs);

};  // namespace cuttlefish
