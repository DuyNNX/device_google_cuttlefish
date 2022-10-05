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
#include "cf_configs_constants.h"
#include "host/libs/config/cuttlefish_config.h"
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
  ParseDisplayConfigs(root["display_params"], configs.display_params);
  return true;
}

void InitDefaultsDisplayConfigs(
    DisplayConfigs<std::string, int, bool>& configs) {
  configs.dpi = CF_DEFAULTS_DPI;
  configs.refresh_rate_hz = CF_DEFAULTS_REFRESH_RATE_HZ;
  configs.x_res = CF_DEFAULTS_X_RES;
  configs.y_res = CF_DEFAULTS_Y_RES;
}
void InitDefaultsGraphicsConfigs(
    GraphicsConfigs<std::string, int, bool>& configs) {
  configs.hwcomposer = CF_DEFAULTS_HWCOMPOSER;
  configs.gpu_mode = CF_DEFAULTS_GPU_MODE;
  configs.record_screen = CF_DEFAULTS_RECORD_SCREEN;
  configs.gpu_capture_binary = CF_DEFAULTS_GPU_CAPTURE_BINARY;
  configs.enable_gpu_udmabuf = CF_DEFAULTS_ENABLE_GPU_UDMABUF;
  configs.enable_gpu_angle = CF_DEFAULTS_ENABLE_GPU_ANGLE;
  configs.display0 = CF_DEFAULTS_DISPLAY0;
  configs.display1 = CF_DEFAULTS_DISPLAY1;
  configs.display2 = CF_DEFAULTS_DISPLAY2;
  configs.display3 = CF_DEFAULTS_DISPLAY3;
  InitDefaultsDisplayConfigs(configs.display_params);
}

bool ValidateGraphicsConfigs(
    const GraphicsConfigs<std::string, int, bool>& configs) {
  return true;
}

}  // namespace cuttlefish