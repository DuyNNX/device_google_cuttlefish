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
#include "cf_configs_deserializer.h"
#include "host/libs/config/cuttlefish_config.h"

DEFINE_string(config_file_path, "", "config file path for default configs");

namespace cuttlefish {
namespace {

bool parseJsonFully(std::string file_path, Json::Value& root) {
  std::string strjson;
  if (!ReadJsonConfigs(file_path, strjson)) return false;

  Json::Reader reader;  //  Reader
  if (!reader.parse(strjson, root)) {
    std::cout << "Parsing JSON string failed" << std::endl;
    return false;
  }
  std::cout << "Parsing JSON string Succeeded" << std::endl;
  return true;
}
int LoadConfigsCvdMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  auto config = CuttlefishConfig::Get();
  if (!config) {
    LOG(ERROR) << "Failed to obtain config object";
    return 1;
  }
  std::cout << "Welcome to the parser " << std::endl;
  Json::Value root;  //  The value of value can be any object
  if (!parseJsonFully(FLAGS_config_file_path, root)) return 1;

  StructuredConfigs<std::string, int, bool> configs;
  if (!ParseStructuredConfigs(root, configs)) {
    std::cout << "Mapping failed" << std::endl;
    // return 1;
  }

  std::cout << "Mapping Succeeded" << std::endl;
  std::vector<std::string> serializedData;
  DeserializeConfigs(configs, serializedData);

  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::LoadConfigsCvdMain(argc, argv);
}
