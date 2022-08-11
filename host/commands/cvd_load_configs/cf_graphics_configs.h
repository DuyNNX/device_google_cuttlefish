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

typedef struct _GraphicsConfigs {
  std::string hwcomposer = "auto";
  std::string gpu_mode = "auto";
  bool record_screen = false;
  std::string gpu_capture_binary = "";
  bool enable_gpu_udmabuf = false;
  bool enable_gpu_angle = false;
  std::string display0 = "";
  std::string display1 = "";
  std::string display2 = "";
  std::string display3 = "";
  typedef struct _display_configs {
    int dpi = 320;
    int refresh_rate_hz = 60;
    int x_res = 720;
    int y_res = 1280;
  } display_configs;
} GraphicsConfigs;

bool ValidateJsonGraphicsConfigs(const Json::Value& root);
bool ParseGraphicsConfigs(const Json::Value& root, GraphicsConfigs& configs);
bool ValidateGraphicsConfigs(const GraphicsConfigs& configs);

};  // namespace cuttlefish
