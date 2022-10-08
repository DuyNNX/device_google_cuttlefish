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
#include <gflags/gflags.h>
#include <fstream>
#include <iostream>
#include <string>
#include "host/commands/cvd/parser/load_configs_parser.h"

DEFINE_string(config_file_path, "", "config file path for default configs");

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  Json::Value json_configs;
  std::vector<std::string> serialized_data;
  if (cuttlefish::ParseJsonFile(FLAGS_config_file_path, json_configs)) {
    if (cuttlefish::ParseCvdConfigs(json_configs, serialized_data)) {
      std::cout << "Parsing succeeded" << std::endl;
      for (auto& parsed_flag : serialized_data) {
        std::cout << parsed_flag << std::endl;
      }
    } else {
      std::cout << "parsing json configs failed" << std::endl;
      return 1;
    }
  } else {
    std::cout << "parsing input file failed" << std::endl;
    return 1;
  }

  return 0;
}