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
template <typename T_string, typename T_int, typename T_bool>
struct CfConfigs {
  T_string name;
  T_int num_instances;
  T_string instance_nums;
  T_int base_instance_num;
  T_string assembly_dir;
  T_string instance_dir;
  BinariesConfigs<T_string, T_int, T_bool> binaries;
  std::vector<InstanceConfigs<T_string, T_int, T_bool>> instances;
};

bool ParseJsonFile(std::string file_path, Json::Value& root);

bool ValidateJsonCfConfigs(const Json::Value& root);
void InitDefaultsCfConfigs(CfConfigs<std::string, int, bool>& configs);
bool ParseCfConfigs(const Json::Value& root,
                    CfConfigs<std::string, int, bool>& configs);
bool ValidateCfConfigs(CfConfigs<std::string, int, bool>& configs);

};  // namespace cuttlefish
