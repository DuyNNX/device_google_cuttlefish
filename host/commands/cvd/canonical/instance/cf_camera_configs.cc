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

#include "cf_camera_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"
namespace cuttlefish {
std::map<std::string, Json::ValueType> camerakeyMap = {
    {"camera_server_port", Json::ValueType::intValue}};

bool ValidateJsonCameraConfigs(const Json::Value& root) {
  if (!validateTypo(root, camerakeyMap)) return false;
  return true;
}
bool ParseCameraConfigs(const Json::Value& root,
                        CameraConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_INT(configs, root, camera_server_port);
  return true;
}
bool ValidateCameraConfigs(
    const CameraConfigs<std::string, int, bool>& configs) {
  return true;
}
void InitDefaultsCameraConfigs(CameraConfigs<std::string, int, bool>& configs) {
  configs.camera_server_port = CF_DEFAULTS_CAMERA_SERVER_PORT;
}
}  // namespace cuttlefish