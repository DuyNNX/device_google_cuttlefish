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
#include "cf_graphics_configs.h"
#include "cf_configs_common.h"
namespace cuttlefish {
std::map<std::string, Json::ValueType> displayKeyMap = {
    {"dpi", Json::ValueType::intValue},
    {"refresh_rate_hz", Json::ValueType::intValue},
    {"x_res", Json::ValueType::intValue},
    {"y_res", Json::ValueType::intValue}};

std::map<std::string, Json::ValueType> graphicsKeyMap = {
    {"hwcomposer", Json::ValueType::stringValue},
    {"gpu_mode", Json::ValueType::stringValue},
    {"record_screen", Json::ValueType::booleanValue},
    {"gpu_capture_binary", Json::ValueType::stringValue},
    {"enable_gpu_udmabuf", Json::ValueType::booleanValue},
    {"enable_gpu_angle", Json::ValueType::booleanValue},
    {"display0", Json::ValueType::stringValue},
    {"display1", Json::ValueType::stringValue},
    {"display2", Json::ValueType::stringValue},
    {"display3", Json::ValueType::stringValue},
    {"display_params", Json::ValueType::objectValue}};

void InitDefaultsDisplayConfigs(
    DisplayConfigs<std::string, int, bool>& configs);

bool ParseDisplayConfigs(const Json::Value& root,
                         DisplayConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_INT(configs, root, dpi)
  JSON_PARSE_INT(configs, root, refresh_rate_hz)
  JSON_PARSE_INT(configs, root, x_res)
  JSON_PARSE_INT(configs, root, y_res)
  return true;
}

bool ValidateJsonGraphicsConfigs(const Json::Value& root) {
  if (!validateTypo(root, graphicsKeyMap)) {
    return false;
  }
  if (root.isMember("display_params") &&
      !validateTypo(root["display_params"], displayKeyMap)) {
    return false;
  }
  return true;
}
bool ParseGraphicsConfigs(const Json::Value& root,
                          GraphicsConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, hwcomposer);
  JSON_PARSE_STRING(configs, root, gpu_mode);
  JSON_PARSE_BOOL(configs, root, record_screen);
  JSON_PARSE_STRING(configs, root, gpu_capture_binary);
  JSON_PARSE_BOOL(configs, root, enable_gpu_udmabuf);
  JSON_PARSE_BOOL(configs, root, enable_gpu_angle);
  JSON_PARSE_STRING(configs, root, display0);
  JSON_PARSE_STRING(configs, root, display1);
  JSON_PARSE_STRING(configs, root, display2);
  JSON_PARSE_STRING(configs, root, display3);
  // TODO: Fix the tree
  ParseDisplayConfigs(root, configs.display_params);
  return true;
}

void InitDefaultsDisplayConfigs(
    DisplayConfigs<std::string, int, bool>& configs) {
  configs.dpi = 320;
  configs.refresh_rate_hz = 60;
  configs.x_res = 720;
  configs.y_res = 1280;
}
void InitDefaultsGraphicsConfigs(
    GraphicsConfigs<std::string, int, bool>& configs) {
  configs.hwcomposer = "auto";
  configs.gpu_mode = "auto";
  configs.record_screen = false;
  configs.gpu_capture_binary = "";
  configs.enable_gpu_udmabuf = false;
  configs.enable_gpu_angle = false;
  configs.display0 = "";
  configs.display1 = "";
  configs.display2 = "";
  configs.display3 = "";
  InitDefaultsDisplayConfigs(configs.display_params);
}

bool ValidateGraphicsConfigs(
    const GraphicsConfigs<std::string, int, bool>& configs) {
  return true;
}

}  // namespace cuttlefish