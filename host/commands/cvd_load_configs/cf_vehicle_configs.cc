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

#include "cf_vehicle_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"
namespace cuttlefish {
std::map<std::string, Json::ValueType> vehicleKeyMap = {
    {"enable_vehicle_hal_grpc_server", Json::ValueType::booleanValue}};
bool ValidateJsonVehicleConfigs(const Json::Value& root) {
  if (!validateTypo(root, vehicleKeyMap)) {
    return false;
  }
  return true;
}

bool ParseVehicleConfigs(const Json::Value& root,
                         VehicleConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_BOOL(configs, root, enable_vehicle_hal_grpc_server);
  return true;
}
bool ValidateVehicleConfigs(
    const VehicleConfigs<std::string, int, bool>& configs) {
  return true;
}

void InitDefaultsVehicleConfigs(
    VehicleConfigs<std::string, int, bool>& configs) {
  configs.enable_vehicle_hal_grpc_server =
      CF_CONFIGS_ENABLE_VEHICLE_HAL_GRPC_SERVER;
}

}  // namespace cuttlefish