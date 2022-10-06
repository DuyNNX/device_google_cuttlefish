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
#include "load_configs_parser.h"

namespace cuttlefish {

// json parameters definitions
std::map<std::string, Json::ValueType> configskeyMap = {
    {"instances", Json::ValueType::arrayValue}};

// Validate data Name and type
bool validateTypo(const Json::Value& root,
                  std::map<std::string, Json::ValueType>& map) {
  for (const std::string& flag : root.getMemberNames()) {
    if (map.count(flag) == 0) {
      LOG(WARNING) << "Invalid flag name (typo) , Param --> " << flag
                   << " not recognized";
      return false;
    }
    if (!root["flag"].isConvertibleTo(map["flag"])) {
      LOG(WARNING) << "Invalid flag type " << flag;
      return false;
    }
  }
  return true;
}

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

  Json::Reader reader;  //  Reader
  if (!reader.parse(strjson, root)) {
    LOG(WARNING) << "Loading/Parsing JSON file failed";
    return false;
  }
  LOG(DEBUG) << "Loading/Parsing JSON file Succeeded";
  return true;
}

bool ValidateJsonCfConfigs(const Json::Value& root) {
  if (!validateTypo(root, configskeyMap)) {
    LOG(WARNING) << "Typo in config main parameters";
    return false;
  }
  if (!root.isMember("instances")) {
    return false;
  }

  return true;
}

void SerializeConfigs(const Json::Value& root,
                      std::vector<std::string>& result) {
  int num_insatnces = root["instances"].size();
  LOG(DEBUG) << "num_insatnces = " << num_insatnces;
  std::string flag = "--num_insatnces=" + std::to_string(num_insatnces);
  result.push_back(flag);
}

bool ParseCvdConfigs(const std::string& fileName,
                     std::vector<std::string>& serializedData) {
  Json::Value root;
  if (!ParseJsonFile(fileName, root)) {
    LOG(WARNING) << "Loading Json file failed";
    return false;
  }

  if (!ValidateJsonCfConfigs(root)) {
    LOG(WARNING) << "Loaded Json validation failed";
    return false;
  }

  SerializeConfigs(root, serializedData);
  return true;
}

}  // namespace cuttlefish