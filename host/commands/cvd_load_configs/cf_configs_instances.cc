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
#include "cf_configs_instances.h"
#include <iostream>
#include "cf_configs_common.h"
#include "cf_configs_constants.h"
namespace cuttlefish {

std::map<std::string, Json::ValueType> instancekeyMap = {
    {"vm", Json::ValueType::objectValue},
    {"reporting", Json::ValueType::objectValue},
    {"boot", Json::ValueType::objectValue},
    {"disk", Json::ValueType::objectValue},
    {"graphics", Json::ValueType::objectValue},
    {"camera", Json::ValueType::objectValue},
    {"connectivity", Json::ValueType::objectValue},
    {"audio", Json::ValueType::objectValue},
    {"streaming", Json::ValueType::objectValue},
    {"adb", Json::ValueType::objectValue},
    {"vehicle", Json::ValueType::objectValue},
    {"location", Json::ValueType::objectValue},
    {"metrics", Json::ValueType::objectValue}};

bool ValidateJsonInstanceConfigs(const Json::Value& root) {
  if (!validateTypo(root, instancekeyMap)) {
    return false;
  }
  std::string key = "vm";
  if (root.isMember(key) && !ValidateJsonVmConfigs(root[key])) {
    return false;
  }
  key = "reporting";
  if (root.isMember(key) && !ValidateJsonReportingConfigs(root[key])) {
    return false;
  }

  key = "boot";
  if (root.isMember(key) && !ValidateJsonBootConfigs(root[key])) {
    return false;
  }

  key = "disk";
  if (root.isMember(key) && !ValidateJsonDiskConfigs(root[key])) {
    return false;
  }

  key = "graphics";
  if (root.isMember(key) && !ValidateJsonGraphicsConfigs(root[key])) {
    return false;
  }

  key = "camera";
  if (root.isMember(key) && !ValidateJsonCameraConfigs(root[key])) {
    return false;
  }

  key = "connectivity";
  if (root.isMember(key) && !ValidateJsonConnectivityConfigs(root[key])) {
    return false;
  }

  key = "audio";
  if (root.isMember(key) && !ValidateJsonAudioConfigs(root[key])) {
    return false;
  }

  key = "streaming";
  if (root.isMember(key) && !ValidateJsonStreamingConfigs(root[key])) {
    return false;
  }

  key = "adb";
  if (root.isMember(key) && !ValidateJsonAdbConfigs(root[key])) {
    return false;
  }

  key = "vehicle";
  if (root.isMember(key) && !ValidateJsonVehicleConfigs(root[key])) {
    return false;
  }

  key = "location";
  if (root.isMember(key) && !ValidateJsonLocationConfigs(root[key])) {
    return false;
  }

  key = "metrics";
  if (root.isMember(key) && !ValidateJsonMetricsConfigs(root[key])) {
    return false;
  }

  return true;
}

bool ValidateJsonInstancesArrConfigs(const Json::Value& root) {
  std::cout << "-------------INST ARR-----------------" << std::endl;
  print_tree("", root);
  std::cout << "--------------------------------------" << std::endl;
  unsigned int vecSize = root.size();
  std::cout << "Instance JSON Aray size = " << vecSize << std::endl;
#if 0
  for (unsigned int i = 0; i < vecSize; i++) {
    std::cout << "Instance " << i << " Start validation" << std::endl;
    if (!ValidateJsonInstanceConfigs(root[i])) {
      std::cout << "Instance " << i << " Validate failed" << std::endl;
      return false;
    }
  }
#endif
  return true;
}

bool ParseInstanceConfigs(const Json::Value& root,
                          InstanceConfigs<std::string, int, bool>& configs) {
  std::string key = "vm";
  if (root.isMember(key)) {
    ParseVmConfigs(root[key], configs.vm);
  }

  key = "reporting";
  if (root.isMember(key)) {
    ParseReportingConfigs(root[key], configs.reporting);
  }

  key = "boot";
  if (root.isMember(key)) {
    ParseBootConfigs(root[key], configs.boot);
  }

  key = "disk";
  if (root.isMember(key)) {
    ParseDiskConfigs(root[key], configs.disk);
  }

  key = "graphics";
  if (root.isMember(key)) {
    ParseGraphicsConfigs(root[key], configs.graphics);
  }

  key = "camera";
  if (root.isMember(key)) {
    ParseCameraConfigs(root[key], configs.camera);
  }

  key = "connectivity";
  if (root.isMember(key)) {
    ParseConnectivityConfigs(root[key], configs.connectivity);
  }

  key = "audio";
  if (root.isMember(key)) {
    ParseAudioConfigs(root[key], configs.audio);
  }

  key = "streaming";
  if (root.isMember(key)) {
    ParseStreamingConfigs(root[key], configs.streaming);
  }

  key = "adb";
  if (root.isMember(key)) {
    ParseAdbConfigs(root[key], configs.adb);
  }

  key = "vehicle";
  if (root.isMember(key)) {
    ParseVehicleConfigs(root[key], configs.vehicle);
  }

  key = "location";
  if (root.isMember(key)) {
    ParseLocationConfigs(root[key], configs.location);
  }

  key = "metrics";
  if (root.isMember(key)) {
    ParseMetricsConfigs(root[key], configs.metrics);
  }
  return true;
}

bool ParseInstancesArrConfigs(
    const Json::Value& root,
    std::vector<InstanceConfigs<std::string, int, bool>>& configs) {
  int size = root.size();
  std::cout << "Parse Instances size= " << size << std::endl;
  for (int i = 0; i < size; i++) {
    InstanceConfigs<std::string, int, bool> inst;
    ParseInstanceConfigs(root[i], inst);
    // Push configs to array
    configs.push_back(inst);
  }
  std::cout << "out Parsed Instances size= " << configs.size() << std::endl;
  return true;
}

void InitDefaultsInstanceConfigs(
    InstanceConfigs<std::string, int, bool>& configs, int instanceId) {
  InitDefaultsVmConfigs(configs.vm);
  InitDefaultsReportingConfigs(configs.reporting);
  InitDefaultsBootConfigs(configs.boot);
  InitDefaultsDiskConfigs(configs.disk);
  InitDefaultsGraphicsConfigs(configs.graphics);
  InitDefaultsCameraConfigs(configs.camera);
  InitDefaultsConnectivityConfigs(configs.connectivity);
  InitDefaultsAudioConfigs(configs.audio);
  InitDefaultsStreamingConfigs(configs.streaming, instanceId);
  InitDefaultsAdbConfigs(configs.adb);
  InitDefaultsVehicleConfigs(configs.vehicle);
  InitDefaultsLocationConfigs(configs.location);
  InitDefaultsMetricsConfigs(configs.metrics);
}

void InitDefaultsInstancesArrConfigs(
    std::vector<InstanceConfigs<std::string, int, bool>>& configs) {
  unsigned int vecSize = configs.size();

  for (unsigned int i = 0; i < vecSize; i++) {
    InitDefaultsInstanceConfigs(configs[i], i);
  }
}

bool ValidateInstanceConfigs(
    const InstanceConfigs<std::string, int, bool>& configs) {
  if (!ValidateVmConfigs(configs.vm)) return false;
  if (!ValidateReportingConfigs(configs.reporting)) return false;
  if (!ValidateBootConfigs(configs.boot)) return false;
  if (!ValidateDiskConfigs(configs.disk)) return false;
  if (!ValidateGraphicsConfigs(configs.graphics)) return false;
  if (!ValidateCameraConfigs(configs.camera)) return false;
  if (!ValidateConnectivityConfigs(configs.connectivity)) return false;
  if (!ValidateAudioConfigs(configs.audio)) return false;
  if (!ValidateStreamingConfigs(configs.streaming)) return false;
  if (!ValidateAdbConfigs(configs.adb)) return false;
  if (!ValidateVehicleConfigs(configs.vehicle)) return false;
  if (!ValidateLocationConfigs(configs.location)) return false;
  if (!ValidateMetricsConfigs(configs.metrics)) return false;
  return true;
}

bool ValidateInstancesArrConfigs(
    const std::vector<InstanceConfigs<std::string, int, bool>>& configs) {
  int size = configs.size();
  std::cout << "Valid Instances size= " << size << std::endl;
  for (int i = 0; i < size; i++) {
    ValidateInstanceConfigs(configs[i]);
  }
  return true;
}

}  // namespace cuttlefish