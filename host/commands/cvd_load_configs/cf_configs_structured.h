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
typedef struct _InstanceConfigs {
  VmConfigs vm_configs;
  ReportingConfigs rporting_ronfigs;
  BootConfigs boot_configs;
  DiskConfigs disk_configs;
  GraphicsConfigs graphics_configs;
  CameraConfigs camera_configs;
  ConnectivityConfigs connectivityConfigs;
  AudioConfigs audio_configs;
  StreamingConfigs streaming_configs;
  AdbConfigs adb_configs;
  VehicleConfigs vehicle_configs;
  LocationConfigs location_configs;
  MetricsConfigs metrics_configs;
} InstanceConfigs;
typedef struct _StructuredConfigs {
  std::string name = "profileName";
  int num_instances = 1;
  std::string instance_nums = "";
  int base_instance_num = 1;
  std::string assembly_dir =
      "/usr/local/google/home/moelsherif/cuttlefish_assembly";
  std::string instance_dir = "/usr/local/google/home/moelsherif/cuttlefish";
  BinariesConfigs binaries_configs;
  std::vector<InstanceConfigs> instances_configs;
} StructuredConfigs;

bool ValidateJsonStructuredConfigs(const Json::Value& root);
bool ParseStructuredConfigs(const Json::Value& root,
                            StructuredConfigs& configs);
bool ValidateStructuredConfigs(const StructuredConfigs& configs);

};  // namespace cuttlefish
