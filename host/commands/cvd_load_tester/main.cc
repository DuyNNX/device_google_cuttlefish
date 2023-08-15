
/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include <fstream>
#include <iostream>
#include <string>

#include <android-base/logging.h>
#include <gflags/gflags.h>

#include "host/commands/cvd/parser/load_configs_parser.h"

DEFINE_string(config_file_path, "", "config file path for default configs");

namespace cuttlefish {

int CvdLoadParserMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  auto json_configs = ParseJsonFile(FLAGS_config_file_path);
  if (!json_configs.ok()) {
    LOG(INFO) << "parsing input file failed";
    return 1;
  }
  auto load_directories =
      GenerateLoadDirectories(json_configs.value()["instances"].size());
  if (!load_directories.ok()) {
    LOG(INFO) << "generating necesarry directories failed";
    LOG(INFO) << load_directories.error().Trace();
    return 1;
  }
  auto cvd_flags = ParseCvdConfigs(*json_configs, load_directories.value());
  if (!cvd_flags.ok()) {
    LOG(INFO) << "parsing json configs failed";
    LOG(INFO) << cvd_flags.error().Trace();
    return 1;
  }

  LOG(INFO) << "Parsing succeeded";
  LOG(INFO) << "launch flags";
  for (auto& flag : cvd_flags->launch_cvd_flags) {
    LOG(INFO) << flag;
  }
  if (cvd_flags->fetch_cvd_flags) {
    LOG(INFO) << "fetch flags";
    for (auto& flag : *cvd_flags->fetch_cvd_flags) {
      LOG(INFO) << flag;
    }
  }
  return 0;
}

}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::CvdLoadParserMain(argc, argv);
}
