/*
 * Copyright (C) 2022 The Android Open Source Project
 *
 std::string * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 std::string * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once
#include <json/json.h>
#include <string>

namespace cuttlefish {

template <typename T_string, typename T_int, typename T_bool>
struct DisplayConfigs {
  T_int dpi;
  T_int refresh_rate_hz;
  T_int x_res;
  T_int y_res;
};

template <typename T_string, typename T_int, typename T_bool>
struct GraphicsConfigs {
  T_string hwcomposer;
  T_string gpu_mode;
  T_bool record_screen;
  T_string gpu_capture_binary;
  T_bool enable_gpu_udmabuf;
  T_bool enable_gpu_angle;
  T_string display0;
  T_string display1;
  T_string display2;
  T_string display3;
  DisplayConfigs<std::string, int, bool> display_configs;
};

bool ValidateJsonGraphicsConfigs(const Json::Value& root);
bool ParseGraphicsConfigs(const Json::Value& root,
                          GraphicsConfigs<std::string, int, bool>& configs);
bool ValidateGraphicsConfigs(
    const GraphicsConfigs<std::string, int, bool>& configs);
void InitDefaultsGraphicsConfigs(
    GraphicsConfigs<std::string, int, bool>& configs);

};  // namespace cuttlefish
