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
#include "cf_binaries_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"
namespace cuttlefish {
std::map<std::string, Json::ValueType> binariesKeyMap = {
    {"system_image_dir", Json::ValueType::stringValue}};

bool ValidateJsonBinariesConfigs(const Json::Value& root) {
  if (!validateTypo(root, binariesKeyMap)) return false;
  if (!root.isMember("system_image_dir")) return false;
  return true;
}

bool ParseBinariesConfigs(const Json::Value& root,
                          BinariesConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, system_image_dir);
  return true;
}

bool ValidateBinariesConfigs(
    const BinariesConfigs<std::string, int, bool>& configs) {
  return true;
}

void InitDefaultsBinariesConfigs(
    BinariesConfigs<std::string, int, bool>& configs) {
  configs.system_image_dir = CF_CONFIGS_SYSTEM_IMAGE_DIR;
}
}  // namespace cuttlefish