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
bool ParseDisplayConfigs(const Json::Value& root,
                         DisplayConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_INT(configs, root, dpi)
  JSON_PARSE_INT(configs, root, refresh_rate_hz)
  JSON_PARSE_INT(configs, root, x_res)
  JSON_PARSE_INT(configs, root, y_res)
  return true;
}

bool ValidateJsonGraphicsConfigs(const Json::Value& root) { return true; }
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
  ParseDisplayConfigs(root, configs.display_configs);
  return true;
}
bool ValidateGraphicsConfigs(
    const GraphicsConfigs<std::string, int, bool>& configs) {
  return true;
}
}  // namespace cuttlefish