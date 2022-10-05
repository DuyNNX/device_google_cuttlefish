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

#include <signal.h>
#include <chrono>
#include <ctime>
#include <deque>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <gflags/gflags.h>

#include <common/libs/fs/shared_buf.h>
#include <common/libs/fs/shared_fd.h>
#include <common/libs/fs/shared_select.h>
#include <host/libs/config/cuttlefish_config.h>
#include <host/libs/config/logging.h>

#include <iostream>
#include "cf_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"
#include "common/libs/utils/files.h"
namespace cuttlefish {
void InitDefaultsCfCommonConfigs(CfConfigs& configs);

bool ParseJsonFile(std::string file_path, Json::Value& root) {
  std::string strjson;
  if (!FileExists(file_path)) {
    std::cout << "File doesn't Exist " << std::endl;
    return false;
  }
  std::fstream ifile(file_path);
  if (!ifile.is_open()) {
    std::cout << "Failed to open file " << std::endl;
    return false;
  }

  std::string strline;
  while (getline(ifile, strline)) {
    strjson += strline;
  }
  ifile.close();
  std::cout << "Loading file completed" << std::endl;

  Json::Reader reader;  //  Reader
  if (!reader.parse(strjson, root)) {
    std::cout << "Loading/Parsing JSON file failed" << std::endl;
    return false;
  }
  std::cout << "Loading/Parsing JSON file Succeeded" << std::endl;
  return true;
}

std::map<std::string, Json::ValueType> configskeyMap = {
    {"name", Json::ValueType::stringValue},
    {"format", Json::ValueType::stringValue},
    {"num_instances", Json::ValueType::intValue},
    {"instance_nums", Json::ValueType::stringValue},
    {"base_instance_num", Json::ValueType::intValue},
    {"assembly_dir", Json::ValueType::stringValue},
    {"instance_dir", Json::ValueType::stringValue},
    {"binaries", Json::ValueType::objectValue},
    {"instances", Json::ValueType::arrayValue}};

bool ValidateMandatoryConfigs(const Json::Value& root) {
  JSON_VALIDATE_EXISTENCE(root, "name");
  JSON_VALIDATE_EXISTENCE(root, "num_instances");
  JSON_VALIDATE_EXISTENCE(root, "instance_nums");
  JSON_VALIDATE_EXISTENCE(root, "base_instance_num");
  JSON_VALIDATE_EXISTENCE(root, "assembly_dir");
  JSON_VALIDATE_EXISTENCE(root, "instance_dir");
  // JSON_VALIDATE_EXISTENCE(root, "binaries");
  return true;
}

bool ValidateJsonCfConfigs(const Json::Value& root) {
  // std::cout << "-------------VALID JSON-----------------" << std::endl;
  // print_tree("", root);
  // std::cout << "--------------------------------------" << std::endl;
  //  Validate typo
  if (!validateTypo(root, configskeyMap)) {
    std::cout << " Typo in vonfig main parameters" << std::endl;
    return false;
  }

  // Validate mandatory configs (No longer needed)
  // TODO : remove ValidateMandatoryConfigs
  /// if (!ValidateMandatoryConfigs(root)) {
  // std::cout << " Missing mandatory configs" << std::endl;
  // return false;
  //}

  if (root.isMember("binaries") &&
      !ValidateJsonBinariesConfigs(root["binaries"]))
    return false;

  if (root.isMember("instances")) {
    // start of loop part
    Json::Value instancesJson = root["instances"];
    std::cout << " instancesJson size = " << instancesJson.size() << std::endl;
    for (unsigned int i = 0; i < instancesJson.size(); i++) {
      std::cout << "Instance " << i << " Start validation" << std::endl;
      if (!ValidateJsonInstanceConfigs(instancesJson[i])) {
        std::cout << "Instance " << i << " Validate failed" << std::endl;
        return false;
      }
    }
  }

  return true;
}

void ParseCfMandatoryConfigs(const Json::Value& root, CfConfigs& configs) {
  JSON_PARSE_STRING(configs, root, name);
  JSON_PARSE_INT(configs, root, num_instances);
  JSON_PARSE_STRING(configs, root, instance_nums);
  JSON_PARSE_INT(configs, root, base_instance_num);
  JSON_PARSE_STRING(configs, root, assembly_dir);
  JSON_PARSE_STRING(configs, root, instance_dir);
}

bool ParseCfConfigs(const Json::Value& root, CfConfigs& configs) {
  InitDefaultsCfCommonConfigs(configs);
  ParseCfMandatoryConfigs(root, configs);
  std::string key = "binaries";
  if (root.isMember(key) &&
      !ParseBinariesConfigs(root[key], configs.binaries)) {
    std::cout << "ParseBinariesConfigs failed" << std::endl;
    return false;
  }
  // Allocate and initiate instances
  for (int i = 0; i < configs.num_instances; i++) {
    InstanceConfigs inst;
    InitDefaultsInstanceConfigs(inst, i);
    configs.instances.push_back(inst);
  }

  key = "instances";
  if (root.isMember(key) &&
      !ParseInstancesArrConfigs(root[key], configs.instances)) {
    std::cout << "ParseInstanceConfigs failed" << std::endl;
    return false;
  }

  return true;
}

void InitDefaultsCfCommonConfigs(CfConfigs& configs) {
  configs.name = CF_DEFAULTS_NAME;
  configs.num_instances = CF_DEFAULTS_NUM_INSTANCES;
  configs.instance_nums = CF_DEFAULTS_INSTANCE_NUMS;
  configs.base_instance_num = CF_DEFAULTS_BASE_INSTANCE_NUM;
  configs.assembly_dir = CF_DEFAULTS_ASSEMBLY_DIR;
  configs.instance_dir = CF_DEFAULTS_INSTANCE_DIR;
  InitDefaultsBinariesConfigs(configs.binaries);
}

// TODO : Implement if needed
bool ValidateCfConfigs(CfConfigs& configs) { return true; }

bool LoadConfigsCvdMain(const std::string& fileName, CfConfigs& configs,
                        std::vector<std::string>& serializedData) {
  std::cout << "Welcome to the parser " << std::endl;
  Json::Value root;
  if (!ParseJsonFile(fileName, root)) {
    std::cout << "Loading Json file failed" << std::endl;
    return false;
  }

  if (!ValidateJsonCfConfigs(root)) {
    std::cout << "Loaded Json validation failed" << std::endl;
    return false;
  }

  if (!ParseCfConfigs(root, configs)) {
    std::cout << "Mapping failed" << std::endl;
    return false;
  }
  std::cout << "Mapping Succeeded" << std::endl;

  DeserializeConfigs(configs, serializedData);
  return true;
}

}  // namespace cuttlefish