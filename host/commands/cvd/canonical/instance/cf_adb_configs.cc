/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include "cf_adb_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"
namespace cuttlefish {
std::map<std::string, Json::ValueType> AdbkeyMap = {
    {"run_adb_connector", Json::ValueType::booleanValue},
    {"adb_mode", Json::ValueType::stringValue}};

bool ValidateJsonAdbConfigs(const Json::Value& root) {
  return validateTypo(root, AdbkeyMap);
}

void InitDefaultsAdbConfigs(AdbConfigs<std::string, int, bool>& configs) {
  configs.run_adb_connector = CF_DEFAULTS_RUN_ADB_CONNECTOR;
  configs.adb_mode = CF_DEFAULTS_ADB_MODE;
}

bool ParseAdbConfigs(const Json::Value& root,
                     AdbConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_BOOL(configs, root, run_adb_connector);
  JSON_PARSE_STRING(configs, root, adb_mode);
  return true;
}

bool ValidateAdbConfigs(const AdbConfigs<std::string, int, bool>& configs) {
  return true;
}
}  // namespace cuttlefish