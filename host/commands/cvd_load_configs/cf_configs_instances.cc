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
#include <iostream>
#include "cf_configs_common.h"
#include "cf_configs_structured.h"
namespace cuttlefish {

bool ParseInstanceConfigs(
    const Json::Value& root,
    std::vector<InstanceConfigs<std::string, int, bool>> configs) {
  int size = root.size();
  std::cout << " Instances size= " << size << std::endl;
  for (int i = 0; i < size; i++) {
    const Json::Value currRoot = root[i];
    InstanceConfigs<std::string, int, bool> inst;

    if (root.isMember("vm")) {
      ParseVmConfigs(currRoot, inst.vm);
    }
    if (root.isMember("reporting")) {
      ParseReportingConfigs(currRoot, inst.reporting);
    }

    if (root.isMember("boot")) {
      ParseBootConfigs(currRoot, inst.boot);
    }

    if (root.isMember("disk")) {
      ParseDiskConfigs(currRoot, inst.disk);
    }

    if (root.isMember("graphics")) {
      ParseGraphicsConfigs(currRoot, inst.graphics);
    }

    if (root.isMember("camera")) {
      ParseCameraConfigs(currRoot, inst.camera);
    }

    if (root.isMember("connectivity")) {
      ParseConnectivityConfigs(currRoot, inst.connectivity);
    }

    if (root.isMember("audio")) {
      ParseAudioConfigs(currRoot, inst.audio);
    }

    if (root.isMember("streaming")) {
      ParseStreamingConfigs(currRoot, inst.streaming);
    }

    if (root.isMember("adb")) {
      ParseAdbConfigs(currRoot, inst.adb);
    }

    if (root.isMember("vehicle")) {
      ParseVehicleConfigs(currRoot, inst.vehicle);
    }

    if (root.isMember("location")) {
      ParseLocationConfigs(currRoot, inst.location);
    }

    if (root.isMember("location")) {
      ParseLocationConfigs(currRoot, inst.location);
    }

    if (root.isMember("metrics")) {
      ParseMetricsConfigs(currRoot, inst.metrics);
    }

    // Push configs to array
    configs.push_back(inst);
  }

  return true;
}

void InitDefaultsInstanceConfigs(
    InstanceConfigs<std::string, int, bool>& configs) {
  InitDefaultsVmConfigs(configs.vm);
  InitDefaultsReportingConfigs(configs.reporting);
  InitDefaultsBootConfigs(configs.boot);
  InitDefaultsDiskConfigs(configs.disk);
  InitDefaultsGraphicsConfigs(configs.graphics);
  InitDefaultsCameraConfigs(configs.camera);
  InitDefaultsConnectivityConfigs(configs.connectivity);
  InitDefaultsAudioConfigs(configs.audio);
  InitDefaultsStreamingConfigs(configs.streaming);
  InitDefaultsAdbConfigs(configs.adb);
  InitDefaultsVehicleConfigs(configs.vehicle);
  InitDefaultsLocationConfigs(configs.location);
  InitDefaultsMetricsConfigs(configs.metrics);
}

bool ValidateJsonInstanceConfigs(const Json::Value& root) { return true; }
bool ValidateInstanceConfigs(
    const InstanceConfigs<std::string, int, bool>& configs) {
  return true;
}
}  // namespace cuttlefish