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

template <typename T_string, typename T_int, typename T_bool>
struct LocationConfigs {
  T_bool start_gnss_proxy;
  T_string fixed_location_file_path;
  T_string gnss_file_path;
};

bool ValidateJsonLocationConfigs(const Json::Value& root);
bool ParseLocationConfigs(const Json::Value& root,
                          LocationConfigs<std::string, int, bool>& configs);
bool ValidateLocationConfigs(
    const LocationConfigs<std::string, int, bool>& configs);

void InitDefaultsLocationConfigs(
    LocationConfigs<std::string, int, bool>& configs);

};  // namespace cuttlefish
