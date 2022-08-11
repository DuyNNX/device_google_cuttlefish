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

bool ParseBinariesConfigs(const Json::Value& input, BinariesConfigs& configs) {
  return true;
}

bool ParseVmConfigs(const Json::Value& input, VmConfigs& configs) {
  return true;
}
bool ParseReportingConfigs(const Json::Value& input,
                           ReportingConfigs& configs) {
  return true;
}
bool ParseBootConfigs(const Json::Value& input, BootConfigs& configs) {
  return true;
}
bool ParseDiskConfigs(const Json::Value& input, DiskConfigs& configs) {
  return true;
}
bool ParseGraphicsConfigs(const Json::Value& input, GraphicsConfigs& configs) {
  return true;
}
bool ParseCameraConfigs(const Json::Value& input, CameraConfigs& configs) {
  return true;
}
bool ParseConnectivityConfigs(const Json::Value& input,
                              ConnectivityConfigs& configs) {
  return true;
}
bool ParseAudioConfigs(const Json::Value& input, AudioConfigs& configs) {
  return true;
}
bool ParseStreamingConfigs(const Json::Value& input,
                           StreamingConfigs& configs) {
  return true;
}
bool ParseAdbConfigs(const Json::Value& input, AdbConfigs& configs) {
  return true;
}
bool ParseVehicleConfigs(const Json::Value& input, VehicleConfigs& configs) {
  return true;
}
bool ParseLocationConfigs(const Json::Value& input, LocationConfigs& configs) {
  return true;
}
bool ParseMetricsConfigs(const Json::Value& input, MetricsConfigs& configs) {
  return true;
}

bool ParseInstanceConfigs(const Json::Value& input,
                          std::vector<InstanceConfigs> configs) {
  for (auto& inst : configs) {
    // TODO : Print content
    if (false == ParseVmConfigs(input, inst.vm_configs)) return false;
    if (false == ParseReportingConfigs(input, inst.rporting_ronfigs))
      return false;
    if (false == ParseBootConfigs(input, inst.boot_configs)) return false;
    if (false == ParseDiskConfigs(input, inst.disk_configs)) return false;
    if (false == ParseGraphicsConfigs(input, inst.graphics_configs))
      return false;
    if (false == ParseCameraConfigs(input, inst.camera_configs)) return false;
    if (false == ParseConnectivityConfigs(input, inst.connectivityConfigs))
      return false;
    if (false == ParseAudioConfigs(input, inst.cudio_configs)) return false;
    if (false == ParseStreamingConfigs(input, inst.streaming_configs))
      return false;
    if (false == ParseAdbConfigs(input, inst.adb_configs)) return false;
    if (false == ParseVehicleConfigs(input, inst.vehicle_configs)) return false;
    if (false == ParseLocationConfigs(input, inst.location_configs))
      return false;
    if (false == ParseMetricsConfigs(input, inst.metrics_configs)) return false;
  }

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