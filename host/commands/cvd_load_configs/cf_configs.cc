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
#include "common/libs/utils/files.h"

namespace cuttlefish {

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
    std::cout << "Parsing JSON string failed" << std::endl;
    return false;
  }
  std::cout << "Parsing JSON string Succeeded" << std::endl;
  return true;
}

std::map<std::string, Json::ValueType> configskeyMap = {
    {"name", Json::ValueType::stringValue},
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
  JSON_VALIDATE_EXISTENCE(root, "binaries");
  JSON_VALIDATE_EXISTENCE(root, "instances");
  return true;
}

bool ValidateStructuredConfigs(const Json::Value& root) {
  // Validate typo
  if (!validateTypo(root, configskeyMap)) {
    std::cout << " Typo in vonfig main parameters" << std::endl;
    return false;
  }

  // Validate mandatory configs
  if (!ValidateMandatoryConfigs(root)) {
    std::cout << " Missing mandatory configs" << std::endl;
    return false;
  }

  if (!ValidateJsonBinariesConfigs(root["binaries"])) {
    std::cout << " Validate Binaries failed" << std::endl;
    return false;
  }
  unsigned int vecSize = root["instances"].size();

  for (unsigned int i = 0; i < vecSize; i++) {
    if (!ValidateJsonInstanceConfigs(root["instances"][i])) {
      std::cout << "Instance " << i << " Validate failed" << std::endl;
      return false;
    }
  }

  return true;
}

void ParseStructuredMandatoryConfigs(
    const Json::Value& root,
    StructuredConfigs<std::string, int, bool>& configs) {
  // CHECK(resp.isMember("session_id") && resp["session_id"].isUInt()) << "Bad
  // response from allocd: " << resp; auto session_id =
  // resp["session_id"].asUInt(); isConvertibleTo (ValueType other) const
  /// print_tree("", root);

  if (root.isMember("name")) {
    std::cout << "name = "
              << "name found" << root["name"].asString() << std::endl;
  } else {
    std::cout << "name = "
              << "name Not found" << std::endl;
  }

  std::cout << " name =  " << root["name"].asString() << std::endl;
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
  ParseStructuredMandatoryConfigs(root, configs);
  std::string key = "binaries";
  if (!root.isMember(key) ||
      !ParseBinariesConfigs(root[key], configs.binaries)) {
    std::cout << "ParseBinariesConfigs failed" << std::endl;
    return false;
  }

  key = "instances";
  if (!root.isMember(key) ||
      !ParseInstanceConfigs(root[key], configs.instances)) {
    std::cout << "ParseInstanceConfigs failed" << std::endl;
    return false;
  }

  return true;
}

void InitDefaultsStructuredConfigs(
    StructuredConfigs<std::string, int, bool>& configs) {
  configs.name = "profileName";
  configs.num_instances = 1;
  configs.instance_nums = "";
  configs.base_instance_num = 1;
  configs.assembly_dir =
      "/usr/local/google/home/moelsherif/cuttlefish_assembly";
  configs.instance_dir = "/usr/local/google/home/moelsherif/cuttlefish";
  InitDefaultsBinariesConfigs(configs.binaries);
  unsigned int vecSize = configs.instances.size();

  for (unsigned int i = 0; i < vecSize; i++) {
    InitDefaultsInstanceConfigs(configs.instances[i]);
  }
}

}  // namespace cuttlefish