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

#include "cf_location_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"

namespace cuttlefish {
std::map<std::string, Json::ValueType> locationKeyMap = {
    {"start_gnss_proxy", Json::ValueType::booleanValue},
    {"fixed_location_file_path", Json::ValueType::stringValue},
    {"gnss_file_path", Json::ValueType::stringValue}};

bool ValidateJsonLocationConfigs(const Json::Value& root) {
  if (!validateTypo(root, locationKeyMap)) {
    return false;
  }
  return true;
}
bool ParseLocationConfigs(const Json::Value& root,
                          LocationConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_BOOL(configs, root, start_gnss_proxy);
  JSON_PARSE_STRING(configs, root, fixed_location_file_path);
  JSON_PARSE_STRING(configs, root, gnss_file_path);
  return true;
}
void InitDefaultsLocationConfigs(
    LocationConfigs<std::string, int, bool>& configs) {
  configs.start_gnss_proxy = CF_DEFAULTS_START_GNSS_PROXY;
  configs.fixed_location_file_path = CF_DEFAULTS_FIXED_LOCATION_FILE_PATH;
  configs.gnss_file_path = CF_DEFAULTS_GNSS_FILE_PATH;
}

bool ValidateLocationConfigs(
    const LocationConfigs<std::string, int, bool>& configs) {
  return true;
}
}  // namespace cuttlefish