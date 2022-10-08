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

namespace cuttlefish {

int CvdLoadMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  std::vector<std::string> serialized_data;

#if 1
  Json::Value json_configs;
#else
  auto json_configs = cuttlefish::ParseJsonFile(FLAGS_config_file_path);
  if (!json_configs.ok()) {
    LOG(INFO) << "parsing input file failed";
    return 1;
  }
#endif

  if (!cuttlefish::ParseCvdConfigs(json_configs, serialized_data)) {
    LOG(INFO) << "parsing json configs failed";
    return 1;
  }

  LOG(INFO) << "Parsing succeeded";
  for (auto& parsed_flag : serialized_data) {
    LOG(INFO) << parsed_flag;
  }

  return 0;
}
}  // namespace cuttlefish
int main(int argc, char** argv) { return cuttlefish::CvdLoadMain(argc, argv); }
