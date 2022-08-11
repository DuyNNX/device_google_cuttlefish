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
bool ValidateJsonGraphicsConfigs(const Json::Value& root) { return true; }
bool ParseGraphicsConfigs(const Json::Value& root,
                          GraphicsConfigs<std::string, int, bool>& configs) {
  return true;
}
bool ValidateGraphicsConfigs(
    const GraphicsConfigs<std::string, int, bool>& configs) {
  return true;
}
}  // namespace cuttlefish