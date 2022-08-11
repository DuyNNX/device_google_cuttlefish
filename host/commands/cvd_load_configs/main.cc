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
#include "host/libs/config/cuttlefish_config.h"
using namespace std;
using namespace Json;

DEFINE_string(config_file_path, "", "config file path for default configs");

namespace cuttlefish {
namespace {

int LoadConfigsCvdMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  auto config = CuttlefishConfig::Get();
  if (!config) {
    LOG(ERROR) << "Failed to obtain config object";
    return 1;
  }
  std::cout << "Welcome to the parser " << endl;

  string strjson;
  ReadJsonConfigs(FLAGS_config_file_path, strjson);

  Json::Reader reader;  //  Reader
  Json::Value root;     //  The value of value can be any object
  if (reader.parse(strjson, root)) {
    std::cout << "Parsing string succeded" << endl;
    // TODO: validate mandatory paramaters

    cout << " name" << root["name"].asString() << endl;
    cout << " num_instances  = " << root["num_instances"].asString() << endl;
    cout << " instance_nums   = " << root["instance_nums"].asString() << endl;
    cout << " base_instance_num  = " << root["base_instance_num"].asString()
         << endl;
    const Json::Value instanceArrObj = root["instances"];
    int size = instanceArrObj.size();  //  Number of root nodes

    cout << " size= " << size << endl;
    for (int i = 0; i < size; i++) {
      if (instanceArrObj[i].isMember("vm")) {
        cout << "vm " << instanceArrObj[i]["vm"]["cpus"].asString() << endl;
      }
      if (instanceArrObj[i].isMember("boot")) {
        cout << "boot "
             << instanceArrObj[i]["boot"]["reboot_notification_fd"].asString()
             << endl;
      }
      if (instanceArrObj[i].isMember("disk")) {
        cout << "disk "
             << instanceArrObj[i]["disk"]["blank_metadata_image_mb"].asString()
             << endl;
      }
    }
  } else {
    std::cout << "Parsing string failed" << endl;
    return 1;
  }
  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::LoadConfigsCvdMain(argc, argv);
}
