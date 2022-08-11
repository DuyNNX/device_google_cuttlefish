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
#include "cf_configs_structured.h"
#include <iostream>
#include "cf_configs_common.h"
namespace cuttlefish {

bool ParseInstanceConfigs(
    const Json::Value& root,
    std::vector<InstanceConfigs<std::string, int, bool>> configs) {
  int size = root.size();
  std::cout << " Instances size= " << size << std::endl;
  for (int i = 0; i < size; i++) {
    const Json::Value currRoot = root[i];
    InstanceConfigs<std::string, int, bool> inst;

    if (false == ParseVmConfigs(currRoot, inst.vm_configs)) return false;
    if (false == ParseReportingConfigs(currRoot, inst.rporting_ronfigs))
      return false;
    if (false == ParseBootConfigs(currRoot, inst.boot_configs)) return false;
    if (false == ParseDiskConfigs(currRoot, inst.disk_configs)) return false;
    if (false == ParseGraphicsConfigs(currRoot, inst.graphics_configs))
      return false;
    if (false == ParseCameraConfigs(currRoot, inst.camera_configs))
      return false;
    if (false == ParseConnectivityConfigs(currRoot, inst.connectivityConfigs))
      return false;
    if (false == ParseAudioConfigs(currRoot, inst.audio_configs)) return false;
    if (false == ParseStreamingConfigs(currRoot, inst.streaming_configs))
      return false;
    if (false == ParseAdbConfigs(currRoot, inst.adb_configs)) return false;
    if (false == ParseVehicleConfigs(currRoot, inst.vehicle_configs))
      return false;
    if (false == ParseLocationConfigs(currRoot, inst.location_configs))
      return false;
    if (false == ParseMetricsConfigs(currRoot, inst.metrics_configs))
      return false;

    // Push configs to array
    configs.push_back(inst);
  }

  return true;
}

bool ValidateStructuredMandatoryConfigs(
    const Json::Value& root,
    StructuredConfigs<std::string, int, bool>& configs) {
  JSON_VALIDATE_EXISTENCE(root, name);
  JSON_VALIDATE_EXISTENCE(root, num_instances);
  JSON_VALIDATE_EXISTENCE(root, instance_nums);
  JSON_VALIDATE_EXISTENCE(root, base_instance_num);
  JSON_VALIDATE_EXISTENCE(root, assembly_dir);
  JSON_VALIDATE_EXISTENCE(root, instance_dir);
  return true;
}

void ParseStructuredMandatoryConfigs(
    const Json::Value& root,
    StructuredConfigs<std::string, int, bool>& configs) {
  std::cout << " name" << root["name"].asString() << std::endl;
  std::cout << " num_instances  = " << root["num_instances"].asString()
            << std::endl;
  std::cout << " instance_nums   = " << root["instance_nums"].asString()
            << std::endl;
  std::cout << " base_instance_num  = " << root["base_instance_num"].asString()
            << std::endl;
}

bool ParseStructuredConfigs(
    const Json::Value& root,
    StructuredConfigs<std::string, int, bool>& configs) {
  if (!ValidateStructuredMandatoryConfigs(root, configs)) {
    std::cout << " Missing mandatory configs" << std::endl;
    return false;
  }
  ParseStructuredMandatoryConfigs(root, configs);
  std::string key = "binaries";
  if (!root.isMember(key) ||
      false == ParseBinariesConfigs(root[key], configs.binaries_configs))
    return false;

  key = "instances";
  if (!root.isMember(key) ||
      false == ParseInstanceConfigs(root[key], configs.instances_configs))
    return false;

  return true;
}
}  // namespace cuttlefish