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

#include <chrono>
#include <string>

#include <Eigen/Dense>

/*
  These must align with Goldfish sensor IDs as we reuse Goldfish
  sensor HAL library for Cuttlefish sensor HAL.
*/
inline constexpr int kAccelerationId = 0;
inline constexpr int kGyroscopeId = 1;
inline constexpr int kMagneticId = 2;
inline constexpr int kUncalibMagneticId = 9;
inline constexpr int kUncalibGyroscopeId = 10;
inline constexpr int kUncalibAccelerationId = 17;
/*
  This is reserved specifically for Cuttlefish to identify the device
  orientation relative to the East-North-Up coordinates frame. This is
  not really a sensor but rather input from web UI for us to calculate
  IMU readings.
*/
inline constexpr int kRotationVecId = 31;
inline constexpr int kMaxSensorId = 31;

namespace cuttlefish {
namespace webrtc_streaming {

struct SensorDataEntry {
  int id;
  double x;
  double y;
  double z;
};

class SensorsSimulator {
 public:
  SensorsSimulator();
  // Update sensor values based on new rotation status.
  void RefreshSensors(double x, double y, double z);
  // Fill in sensors data in the order of sensor ids
  void GetSensorsData(const int mask,
                      std::vector<SensorDataEntry>& sensors_data);
  // Loop up the sensor name from the specific sensor id.
  const std::string& SensorIdToName(const int);

 private:
  std::mutex sensors_data_mtx_;
  std::unordered_map<int, Eigen::Vector3d> sensors_data_;
  Eigen::Matrix3d prior_rotation_matrix_, current_rotation_matrix_;
  std::chrono::time_point<std::chrono::high_resolution_clock> last_event_timestamp_;
};
}  // namespace webrtc_streaming
}  // namespace cuttlefish
