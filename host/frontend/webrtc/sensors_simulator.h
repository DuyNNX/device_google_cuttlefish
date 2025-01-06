/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include <Eigen/Dense>

#include <chrono>
#include <string>

#include <json/json.h>

namespace cuttlefish {
namespace webrtc_streaming {

/*
  It must align with Goldfish sensor IDs as we reuse Goldfish
  sensor HAL library for Cuttlefish sensor HAL.
*/
namespace {
const int kAccelerationId = 0;
const int kGyroscopeId = 1;
const int kMagneticId = 2;
const int kUncalibMagneticId = 9;
const int kUncalibGyroscopeId = 10;
const int kUncalibAccelerationId = 17;

const std::vector<std::pair<const int, const std::string>> sensors_lookup = {
    {kAccelerationId, "acceleration"},
    {kGyroscopeId, "gyroscope"},
    {kMagneticId, "magnetic"},
    {kUncalibMagneticId, "magnetic-uncalibrated"},
    {kUncalibGyroscopeId, "gyroscope-uncalibrated"},
    {kUncalibAccelerationId, "acceleration-uncalibrated"}};
}  // namespace

class SensorsSimulator {
 public:
  SensorsSimulator();
  // Update sensor values based on new rotation status.
  void RefreshSensors(double x, double y, double z);
  // Get sensors data in JSON format to be passed as a message.
  Json::Value GetSensorsData();

 private:
  std::mutex sensors_data_mtx_;
  std::unordered_map<int, Eigen::Vector3d> sensors_data_;
  Eigen::Vector3d rot_xyz_;
  Eigen::Matrix3d prior_rotation_matrix_, current_rotation_matrix_;
  std::chrono::time_point<std::chrono::high_resolution_clock> last_event_timestamp_;
};
}  // namespace webrtc_streaming
}  // namespace cuttlefish
