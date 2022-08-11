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
#include <string>

namespace cuttlefish {

typedef struct _ReportingConfigs {
  bool help = false;
  bool helpfull = false;
  std::string helpmatch = "";
  std::string helpon = "";
  bool helppackage = false;
  bool helpshort = false;
  bool helpxml = false;
  bool version = false;
} ReportingConfigs;

bool ValidateJsonReportingConfigs(const Json::Value& root);
bool ParseReportingConfigs(const Json::Value& root, ReportingConfigs& configs);
bool ValidateReportingConfigs(const ReportingConfigs& configs);

};  // namespace cuttlefish
