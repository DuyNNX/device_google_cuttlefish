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
#include "cf_structured_configs.h"
namespace cuttlefish {

bool ParseBinariesConfigs(const Json::Value& input,
                          _StructuredConfigs::BinariesConfigs& configs) {
  return true;
}

bool ParseVmConfigs(const Json::Value& input, StructuredConfigs& configs) {
  return true;
}
bool ParseReportingConfigs(const Json::Value& input,
                           StructuredConfigs& configs) {
  return true;
}
bool ParseBootConfigs(const Json::Value& input, StructuredConfigs& configs) {
  return true;
}
bool ParseDiskConfigs(const Json::Value& input, StructuredConfigs& configs) {
  return true;
}
bool ParseGraphicsConfigs(const Json::Value& input,
                          StructuredConfigs& configs) {
  return true;
}
bool ParseCameraConfigs(const Json::Value& input, StructuredConfigs& configs) {
  return true;
}
bool ParseConnectivityConfigs(const Json::Value& input,
                              StructuredConfigs& configs) {
  return true;
}
bool ParseAudioConfigs(const Json::Value& input, StructuredConfigs& configs) {
  return true;
}
bool ParseStreamingConfigs(const Json::Value& input,
                           StructuredConfigs& configs) {
  return true;
}
bool ParseAdbConfigs(const Json::Value& input, StructuredConfigs& configs) {
  return true;
}
bool ParseVehicleConfigs(const Json::Value& input, StructuredConfigs& configs) {
  return true;
}
bool ParseMetricsConfigs(const Json::Value& input, StructuredConfigs& configs) {
  return true;
}

bool ParseInstanceConfigs(
    const Json::Value& input,
    std::vector<_StructuredConfigs::InstanceConfigs> configs) {
  // if(false == ParseVmConfigs(input , configs)) return false;
  // if(false == ParseReportingConfigs(input , configs)) return false;
  // if(false == ParseBootConfigs(input , configs)) return false;
  // if(false == ParseDiskConfigs(input , configs)) return false;
  // if(false == ParseGraphicsConfigs(input , configs)) return false;
  // if(false == ParseCameraConfigs(input , configs)) return false;
  // if(false == ParseConnectivityConfigs(input , configs)) return false;
  // if(false == ParseAudioConfigs(input , configs)) return false;
  // if(false == ParseStreamingConfigs(input , configs)) return false;
  // if(false == ParseAdbConfigs(input , configs)) return false;
  // if(false == ParseVehicleConfigs(input , configs)) return false;
  // if(false == ParseMetricsConfigs(input , configs)) return false;
  return true;
}

bool ParseStructuredConfigs(const Json::Value& input,
                            StructuredConfigs& configs) {
  if (false == ParseBinariesConfigs(input, configs.binaries_configs))
    return false;
  if (false == ParseInstanceConfigs(input, configs.instances_configs))
    return false;
  return true;
}
}  // namespace cuttlefish