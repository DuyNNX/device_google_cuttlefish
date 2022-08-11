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

#include "cf_reporting_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"

namespace cuttlefish {
std::map<std::string, Json::ValueType> reportingKeyMap = {
    {"help", Json::ValueType::booleanValue},
    {"helpfull", Json::ValueType::booleanValue},
    {"helpmatch", Json::ValueType::stringValue},
    {"helpon", Json::ValueType::stringValue},
    {"helppackage", Json::ValueType::booleanValue},
    {"helpshort", Json::ValueType::booleanValue},
    {"helpxml", Json::ValueType::booleanValue},
    {"version", Json::ValueType::booleanValue},
};

bool ValidateJsonReportingConfigs(const Json::Value& root) {
  if (!validateTypo(root, reportingKeyMap)) {
    return false;
  }
  return true;
}
bool ParseReportingConfigs(const Json::Value& root,
                           ReportingConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_BOOL(configs, root, help);
  JSON_PARSE_BOOL(configs, root, helpfull);
  JSON_PARSE_STRING(configs, root, helpmatch);
  JSON_PARSE_STRING(configs, root, helpon);
  JSON_PARSE_BOOL(configs, root, helppackage);
  JSON_PARSE_BOOL(configs, root, helpshort);
  JSON_PARSE_BOOL(configs, root, helpxml);
  JSON_PARSE_BOOL(configs, root, version);
  return true;
}
void InitDefaultsReportingConfigs(
    ReportingConfigs<std::string, int, bool>& configs) {
  configs.help = false;
  configs.helpfull = false;
  configs.helpmatch = "";
  configs.helpon = "";
  configs.helppackage = false;
  configs.helpshort = false;
  configs.helpxml = false;
  configs.version = false;
}
bool ValidateReportingConfigs(
    const ReportingConfigs<std::string, int, bool>& configs) {
  return true;
}
}  // namespace cuttlefish