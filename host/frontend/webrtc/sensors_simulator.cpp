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

#include "sensors_simulator.h"

const double G = 9.80665;  // meter per second^2
const Eigen::Vector3d kGravityVec{0, G, 0}, kMagneticField{0, 5.9, -48.4};
namespace cuttlefish {
namespace webrtc_streaming {
namespace {

inline double toRadians(double x) { return x * M_PI / 180; }

// Calculate the rotation matrix of the pitch, roll, and yaw angles.
static Eigen::Matrix3d getRotationMatrix(double x, double y, double z) {
  x = toRadians(-x);
  y = toRadians(-y);
  z = toRadians(-z);
  Eigen::Matrix3d rz{{cos(z), -sin(z), 0},
                     {sin(z), cos(z), 0},
                     {0, 0, 1}};
  Eigen::Matrix3d ry{{cos(y), 0, sin(y)},
                     {0, 1, 0},
                     {-sin(y), 0, cos(y)}};
  Eigen::Matrix3d rx{{1, 0, 0},
                    {0, cos(x), -sin(x)},
                    {0, sin(x), cos(x)}};

  Eigen::Matrix3d res = ry * rx;
  return (rz * res);
}

// Calculate new Accelerometer values of the new rotation degrees.
static inline Eigen::Vector3d calculateAcceleration(
    Eigen::Matrix3d current_rotation_matrix) {
  return current_rotation_matrix * kGravityVec;
}

// Calculate new Magnetometer values of the new rotation degrees.
static inline Eigen::Vector3d calculateMagnetometer(
    Eigen::Matrix3d current_rotation_matrix) {
  return current_rotation_matrix * kMagneticField;
}

// Calculate new Gyroscope values of the new rotation degrees.
static Eigen::Vector3d calculateGyroscope(
    double time_dif, Eigen::Matrix3d prior_rotation_matrix,
    Eigen::Matrix3d current_rotation_matrix) {
  Eigen::Matrix3d transition_matrix =
      prior_rotation_matrix * current_rotation_matrix.inverse();

  // Convert rotation matrix to angular velocity numerator.
  Eigen::AngleAxisd angleAxis(transition_matrix);
  double angle = angleAxis.angle();
  Eigen::Vector3d gyro = angleAxis.axis();
  gyro *= angle;
  if (time_dif == 0) {
    return Eigen::Vector3d{0, 0, 0};
  }
  for (int i = 0; i < 3; i++) {
    if (time_dif)
      gyro(i) /= time_dif;
    else
      gyro(i) = 0;
  }
  return gyro;
}
}  // namespace

SensorsSimulator::SensorsSimulator()
    :current_rotation_matrix(getRotationMatrix(0, 0, 0)),
    timestamp(std::chrono::duration_cast<std::chrono::milliseconds>(
              std::chrono::system_clock::now().time_since_epoch())
              .count()) {
  this->prior_rotation_matrix << 0, 0, 0, 0, 0, 0, 0, 0, 0;
}

// Update sensor values based on new rotation status.
void SensorsSimulator::RefreshSensors(double x, double y, double z) {
  this->prior_rotation_matrix = this->current_rotation_matrix;
  this->current_rotation_matrix = getRotationMatrix(x, y, z);
  this->acc_xyz = calculateAcceleration(this->current_rotation_matrix);
  this->mgn_xyz = calculateMagnetometer(this->current_rotation_matrix);
  uint64_t current_time =
      std::chrono::duration_cast<std::chrono::milliseconds>(
          std::chrono::system_clock::now().time_since_epoch())
          .count();
  double time_dif = (current_time - timestamp) * 1e-3; // ms to s
  this->gyro_xyz = calculateGyroscope(time_dif, this->prior_rotation_matrix,
                                      this->current_rotation_matrix);
  this->timestamp = current_time;
}

// Get sensors data in string format to be passed as a message.
std::string SensorsSimulator::GetSensorsData() {
  std::string sensors_data;
  for (int i = 0; i < 3; i++) {
    sensors_data += std::to_string(acc_xyz(i));
    sensors_data += ' ';
  }
  for (int i = 3; i < 6; i++) {
    sensors_data += std::to_string(mgn_xyz(i - 3));
    sensors_data += ' ';
  }
  for (int i = 6; i < 9; i++) {
    sensors_data += std::to_string(gyro_xyz(i - 6));
    sensors_data += ' ';
  }
  sensors_data.pop_back();
  return sensors_data;
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
