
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

#include "host/commands/cvd/parser/cf_configs_common.h"
#include "host/commands/cvd/parser/load_configs_parser.h"

DEFINE_string(src_file_path, "", "config src file path to parse");
DEFINE_string(dst_file_path, "", "config dst file path to parse");

namespace cuttlefish {

int CvdLoadParserMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  auto src_json_configs = cuttlefish::ParseJsonFile(FLAGS_src_file_path);
  if (!src_json_configs.ok()) {
    LOG(INFO) << "parsing src file failed";
    return 1;
  }

  auto dst_json_configs = cuttlefish::ParseJsonFile(FLAGS_dst_file_path);
  if (!dst_json_configs.ok()) {
    LOG(INFO) << "parsing src file failed";
    return 1;
  }

  MergeTwoJsonObjs(*dst_json_configs, *src_json_configs);

  std::cout << "-------dst------" << std::endl
            << *dst_json_configs << std::endl;

  return 0;
}
}  // namespace cuttlefish
int main(int argc, char** argv) {
  return cuttlefish::CvdLoadParserMain(argc, argv);
}
