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
#include <iostream>

#define JSON_PARSE_STRING(dest, src, name) \
  if (src.isMember(#name)) {               \
    dest.name = src[#name].asString();     \
  }
#define JSON_PARSE_INT(dest, src, name) \
  if (src.isMember(#name)) {            \
    dest.name = src[#name].asInt();     \
  }
#define JSON_PARSE_BOOL(dest, src, name) \
  if (src.isMember(#name)) {             \
    dest.name = src[#name].asBool();     \
  }

#define JSON_VALIDATE_EXISTENCE(src, name) \
  if (src.isMember(#name)) {               \
    return false;                          \
  }

// #define JSON_PARSE_STRING(dest,src,name)  dest.name=src[#name].asString()
// #define JSON_PARSE_INT(dest,src,name)  dest.##name = src[#name].asInt()
// #define JSON_PARSE_BOOL(dest,src,name)  dest.##name = src[#name].asBool()

namespace cuttlefish {
bool ParseBinariesConfigs(const Json::Value& root, BinariesConfigs& configs);
bool ParseInstanceConfigs(const Json::Value& root,
                          std::vector<InstanceConfigs> configs);
bool ParseVmConfigs(const Json::Value& root, VmConfigs& configs);
bool ParseReportingConfigs(const Json::Value& root, ReportingConfigs& configs);
bool ParseBootConfigs(const Json::Value& root, BootConfigs& configs);
bool ParseDiskConfigs(const Json::Value& root, DiskConfigs& configs);
bool ParseGraphicsConfigs(const Json::Value& root, GraphicsConfigs& configs);
bool ParseCameraConfigs(const Json::Value& root, CameraConfigs& configs);
bool ParseConnectivityConfigs(const Json::Value& root,
                              ConnectivityConfigs& configs);
bool ParseAudioConfigs(const Json::Value& root, AudioConfigs& configs);
bool ParseStreamingConfigs(const Json::Value& root, StreamingConfigs& configs);
bool ParseAdbConfigs(const Json::Value& root, AdbConfigs& configs);
bool ParseVehicleConfigs(const Json::Value& root, VehicleConfigs& configs);
bool ParseLocationConfigs(const Json::Value& root, LocationConfigs& configs);
bool ParseMetricsConfigs(const Json::Value& root, MetricsConfigs& configs);

bool ParseBinariesConfigs(const Json::Value& root, BinariesConfigs& configs) {
  std::cout << " ParseBinariesConfigs" << std::endl;
  std::string key = "system_image_dir";
  if (!root.isMember(key)) return false;
  configs.system_image_dir = root["system_image_dir"].asString();
  JSON_PARSE_STRING(configs, root, system_image_dir);
  return true;
}

bool ParseVmConfigs(const Json::Value& root, VmConfigs& configs) {
  JSON_PARSE_INT(configs, root, cpus);
  JSON_PARSE_BOOL(configs, root, resume);
  JSON_PARSE_BOOL(configs, root, daemon);
  JSON_PARSE_STRING(configs, root, vm_manager);
  JSON_PARSE_INT(configs, root, vsock_guest_cid);
  JSON_PARSE_BOOL(configs, root, enable_minimal_mode);
  JSON_PARSE_BOOL(configs, root, restart_subprocesses);
  JSON_PARSE_STRING(configs, root, setupwizard_mode);
  JSON_PARSE_BOOL(configs, root, smt);
  JSON_PARSE_BOOL(configs, root, use_allocd);
  JSON_PARSE_BOOL(configs, root, use_sdcard);
  JSON_PARSE_STRING(configs, root, uuid);
  JSON_PARSE_STRING(configs, root, file_verbosity);
  JSON_PARSE_STRING(configs, root, verbosity);
  JSON_PARSE_BOOL(configs, root, run_file_discovery);
  JSON_PARSE_STRING(configs, root, flagfile);
  JSON_PARSE_STRING(configs, root, fromenv);
  JSON_PARSE_STRING(configs, root, tryfromenv);
  JSON_PARSE_STRING(configs, root, undefok);
  JSON_PARSE_INT(configs, root, tab_completion_columns);
  JSON_PARSE_STRING(configs, root, tab_completion_word);
  JSON_PARSE_STRING(configs, root, config);
  JSON_PARSE_INT(configs, root, memory_mb);
  JSON_PARSE_STRING(configs, root, custom_action_config);
  JSON_PARSE_STRING(configs, root, custom_actions);
  return true;
}
bool ParseReportingConfigs(const Json::Value& root, ReportingConfigs& configs) {
  return true;
}
bool ParseBootConfigs(const Json::Value& root, BootConfigs& configs) {
  return true;
}
bool ParseDiskConfigs(const Json::Value& root, DiskConfigs& configs) {
  return true;
}
bool ParseGraphicsConfigs(const Json::Value& root, GraphicsConfigs& configs) {
  return true;
}
bool ParseCameraConfigs(const Json::Value& root, CameraConfigs& configs) {
  return true;
}
bool ParseConnectivityConfigs(const Json::Value& root,
                              ConnectivityConfigs& configs) {
  return true;
}
bool ParseAudioConfigs(const Json::Value& root, AudioConfigs& configs) {
  return true;
}
bool ParseStreamingConfigs(const Json::Value& root, StreamingConfigs& configs) {
  return true;
}
bool ParseAdbConfigs(const Json::Value& root, AdbConfigs& configs) {
  return true;
}
bool ParseVehicleConfigs(const Json::Value& root, VehicleConfigs& configs) {
  return true;
}
bool ParseLocationConfigs(const Json::Value& root, LocationConfigs& configs) {
  return true;
}
bool ParseMetricsConfigs(const Json::Value& root, MetricsConfigs& configs) {
  return true;
}

bool ParseInstanceConfigs(const Json::Value& root,
                          std::vector<InstanceConfigs> configs) {
  int size = root.size();
  std::cout << " Instances size= " << size << std::endl;
  for (int i = 0; i < size; i++) {
    const Json::Value currRoot = root[i];
    InstanceConfigs inst;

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
    if (false == ParseAudioConfigs(currRoot, inst.cudio_configs)) return false;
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

bool ValidateStructuredMandatoryConfigs(const Json::Value& root,
                                        StructuredConfigs& configs) {
  JSON_VALIDATE_EXISTENCE(root, name);
  JSON_VALIDATE_EXISTENCE(root, num_instances);
  JSON_VALIDATE_EXISTENCE(root, instance_nums);
  JSON_VALIDATE_EXISTENCE(root, base_instance_num);
  JSON_VALIDATE_EXISTENCE(root, assembly_dir);
  JSON_VALIDATE_EXISTENCE(root, instance_dir);
  return true;
}

void ParseStructuredMandatoryConfigs(const Json::Value& root,
                                     StructuredConfigs& configs) {
  std::cout << " name" << root["name"].asString() << std::endl;
  std::cout << " num_instances  = " << root["num_instances"].asString()
            << std::endl;
  std::cout << " instance_nums   = " << root["instance_nums"].asString()
            << std::endl;
  std::cout << " base_instance_num  = " << root["base_instance_num"].asString()
            << std::endl;
}

bool ParseStructuredConfigs(const Json::Value& root,
                            StructuredConfigs& configs) {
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