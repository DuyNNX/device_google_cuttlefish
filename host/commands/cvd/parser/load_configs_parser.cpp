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
#include <gflags/gflags.h>
#include <stdio.h>
#include <fstream>
#include <string>

#include "common/libs/utils/files.h"
#include "host/commands/cvd/parser/cf_configs_common.h"
#include "host/commands/cvd/parser/cf_configs_instances.h"
#include "host/commands/cvd/parser/load_configs_parser.h"

namespace cuttlefish {

// json parameters definitions
static std::map<std::string, Json::ValueType> kConfigsKeyMap = {
    {"instances", Json::ValueType::arrayValue}};

bool ParseJsonFile(std::string file_path, Json::Value& root) {
  std::string strjson;
  if (!FileExists(file_path)) {
    LOG(WARNING) << "File doesn't Exist";
    return false;
  }
  std::fstream ifile(file_path);
  if (!ifile.is_open()) {
    LOG(WARNING) << "Failed to open file";
    return false;
  }

  std::string strline;
  while (getline(ifile, strline)) {
    strjson += strline;
  }
  ifile.close();

  LOG(DEBUG) << "Loading file completed";

  Json::Reader reader;
  if (!reader.parse(strjson, root)) {
    LOG(WARNING) << "Loading/Parsing JSON file failed";
    return false;
  }
  LOG(DEBUG) << "Loading/Parsing JSON file Succeeded";
  return true;
}

bool ValidateJsonCfConfigs(const Json::Value& root) {
  if (!ValidateTypo(root, kConfigsKeyMap)) {
    LOG(WARNING) << "Typo in config main parameters";
    return false;
  }
  if (!root.isMember("instances")) {
    return false;
  }

  if (!ValidateInstancesConfigs(root["instances"])) {
    return false;
  }

  return true;
}

void GenerateNumInstancesFlag(const Json::Value& root,
                              std::vector<std::string>& result) {
  int num_instances = root["instances"].size();
  LOG(DEBUG) << "num_instances = " << num_instances;
  std::string flag = "--num_instances=" + std::to_string(num_instances);
  result.push_back(flag);
}

void GenerateCfConfigs(const Json::Value& root,
                       std::vector<std::string>& result) {
  GenerateNumInstancesFlag(root, result);

  GenerateInstancesConfigs(root["instances"], result);
}

bool ParseCvdConfigs(Json::Value& root,
                     std::vector<std::string>& serialized_data) {
  if (!ValidateJsonCfConfigs(root)) {
    LOG(WARNING) << "Loaded Json validation failed";
    return false;
  }

  InitInstancesConfigs(root["instances"]);

  GenerateCfConfigs(root, serialized_data);
  return true;
}

}  // namespace cuttlefish