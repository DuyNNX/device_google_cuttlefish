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

#pragma once
#include <string>

#pragma once
#include <json/json.h>
#include <vector>
#include "cf_configs_instances.h"

namespace cuttlefish {

struct CfConfigs {
  std::string name;
  int num_instances;
  std::string instance_nums;
  int base_instance_num;
  std::string assembly_dir;
  std::string instance_dir;
  BinariesConfigs binaries;
  std::vector<InstanceConfigs> instances;
};

bool ParseJsonFile(std::string file_path, Json::Value& root);

bool ValidateJsonCfConfigs(const Json::Value& root);
bool ParseCfConfigs(const Json::Value& root, CfConfigs& configs);
bool ValidateCfConfigs(CfConfigs& configs);

};  // namespace cuttlefish
