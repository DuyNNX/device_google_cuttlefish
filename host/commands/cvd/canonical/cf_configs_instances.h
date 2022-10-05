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
#include "cf_binaries_configs.h"
#include "host/commands/cvd/canonical/instance/cf_adb_configs.h"
#include "host/commands/cvd/canonical/instance/cf_audio_configs.h"
#include "host/commands/cvd/canonical/instance/cf_boot_configs.h"
#include "host/commands/cvd/canonical/instance/cf_camera_configs.h"
#include "host/commands/cvd/canonical/instance/cf_connectivity_configs.h"
#include "host/commands/cvd/canonical/instance/cf_disk_configs.h"
#include "host/commands/cvd/canonical/instance/cf_graphics_configs.h"
#include "host/commands/cvd/canonical/instance/cf_location_configs.h"
#include "host/commands/cvd/canonical/instance/cf_metrics_configs.h"
#include "host/commands/cvd/canonical/instance/cf_streaming_configs.h"
#include "host/commands/cvd/canonical/instance/cf_vehicle_configs.h"
#include "host/commands/cvd/canonical/instance/cf_vm_configs.h"

namespace cuttlefish {

struct InstanceConfigs {
  VmConfigs vm;
  BootConfigs boot;
  DiskConfigs disk;
  GraphicsConfigs graphics;
  CameraConfigs camera;
  ConnectivityConfigs connectivity;
  AudioConfigs audio;
  StreamingConfigs streaming;
  AdbConfigs adb;
  VehicleConfigs vehicle;
  LocationConfigs location;
  MetricsConfigs metrics;
};

bool ValidateJsonInstanceConfigs(const Json::Value& root);

void InitDefaultsInstanceConfigs(InstanceConfigs& configs, int instanceId);

bool ParseInstancesArrConfigs(const Json::Value& root,
                              std::vector<InstanceConfigs>& configs);

bool ValidateInstancesArrConfigs(const std::vector<InstanceConfigs>& configs);

};  // namespace cuttlefish
