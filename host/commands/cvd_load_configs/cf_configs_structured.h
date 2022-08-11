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
#include <vector>
#include "cf_adb_configs.h"
#include "cf_audio_configs.h"
#include "cf_binaries_configs.h"
#include "cf_boot_configs.h"
#include "cf_camera_configs.h"
#include "cf_connectivity_configs.h"
#include "cf_disk_configs.h"
#include "cf_graphics_configs.h"
#include "cf_location_configs.h"
#include "cf_metrics_configs.h"
#include "cf_reporting_configs.h"
#include "cf_streaming_configs.h"
#include "cf_vehicle_configs.h"
#include "cf_vm_configs.h"

namespace cuttlefish {
template <typename T_string, typename T_int, typename T_bool>
struct InstanceConfigs {
  VmConfigs<T_string, T_int, T_bool> vm_configs;
  ReportingConfigs<T_string, T_int, T_bool> rporting_ronfigs;
  BootConfigs<T_string, T_int, T_bool> boot_configs;
  DiskConfigs<T_string, T_int, T_bool> disk_configs;
  GraphicsConfigs<T_string, T_int, T_bool> graphics_configs;
  CameraConfigs<T_string, T_int, T_bool> camera_configs;
  ConnectivityConfigs<T_string, T_int, T_bool> connectivityConfigs;
  AudioConfigs<T_string, T_int, T_bool> audio_configs;
  StreamingConfigs<T_string, T_int, T_bool> streaming_configs;
  AdbConfigs<T_string, T_int, T_bool> adb_configs;
  VehicleConfigs<T_string, T_int, T_bool> vehicle_configs;
  LocationConfigs<T_string, T_int, T_bool> location_configs;
  MetricsConfigs<T_string, T_int, T_bool> metrics_configs;
};

template <typename T_string, typename T_int, typename T_bool>
struct StructuredConfigs {
  T_string name = "profileName";
  T_int num_instances = 1;
  T_string instance_nums = "";
  T_int base_instance_num = 1;
  T_string assembly_dir =
      "/usr/local/google/home/moelsherif/cuttlefish_assembly";
  T_string instance_dir = "/usr/local/google/home/moelsherif/cuttlefish";
  BinariesConfigs<T_string, T_int, T_bool> binaries_configs;
  std::vector<InstanceConfigs<T_string, T_int, T_bool>> instances_configs;
};

bool ValidateJsonStructuredConfigs(const Json::Value& root);
bool ParseStructuredConfigs(const Json::Value& root,
                            StructuredConfigs<std::string, int, bool>& configs);
bool ValidateStructuredConfigs(
    const StructuredConfigs<std::string, int, bool>& configs);

};  // namespace cuttlefish
