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

#include <android-base/logging.h>
#include <cf_configs.h>
#include <gflags/gflags.h>
#include <fstream>
#include <iostream>
#include <string>
#include "cf_configs_common.h"
#include "cf_configs_constants.h"
#include "cf_configs_deserializer.h"
#include "host/libs/config/cuttlefish_config.h"

DEFINE_string(config_file_path, "", "config file path for default configs");

namespace cuttlefish {
namespace {

bool LoadConfigsCvdMain(std::string fileName,
                        std::vector<std::string> serializedData) {
  std::cout << "Welcome to the parser " << std::endl;
  Json::Value root;  //  The value of value can be any object
  if (!ParseJsonFile(fileName, root)) {
    std::cout << "Loading Json file failed" << std::endl;
    return false;
  }

  if (!ValidateJsonCfConfigs(root)) {
    std::cout << "Loaded Json validation failed" << std::endl;
    return false;
  }
  CfConfigs<std::string, int, bool> configs;

  if (!ParseCfConfigs(root, configs)) {
    std::cout << "Mapping failed" << std::endl;
    return false;
  }
  std::cout << "Mapping Succeeded" << std::endl;

  DeserializeConfigs(configs, serializedData);
  return true;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  std::vector<std::string> serializedData;
  return cuttlefish::LoadConfigsCvdMain(FLAGS_config_file_path, serializedData);
  return 0;
}
