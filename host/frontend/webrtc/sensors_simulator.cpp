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
const std::vector<double> kGravityVec = {0, G, 0},
                          kMagneticField = {0, 5.9, -48.4};
namespace cuttlefish {
namespace webrtc_streaming {
namespace {

inline double toRadians(double x) { return x * M_PI / 180; }

// Get submatrix that excludes row r, column c.
std::vector<std::vector<double>> getSubmatrix(
    std::vector<std::vector<double>> mat, int r, int c) {
  std::vector<std::vector<double>> sub_m;
  for (int i = 0; i < mat.size(); i++) {
    if (i == r) {
      continue;
    }
    std::vector<double> tmp;
    for (int j = 0; j < mat.size(); j++) {
      if (j == c) {
        continue;
      }
      tmp.push_back(mat[i][j]);
    }
    sub_m.push_back(tmp);
  }
  return sub_m;
}

double determinantOfMatrix(std::vector<std::vector<double>> mat) {
  // Only compute results for square matrices.
  if (mat.size() != mat[0].size()) {
    return 0;
  }
  if (mat.size() == 2) {
    return mat[0][0] * mat[1][1] - mat[1][0] * mat[0][1];
  }
  double result = 0.0;
  for (int i = 0; i < mat.size(); i++) {
    double factor = mat[0][i] * (i % 2 ? -1 : 1);
    std::vector<std::vector<double>> sub_m = getSubmatrix(mat, 0, i);
    result += factor * determinantOfMatrix(sub_m);
  }
  return result;
}

std::vector<std::vector<double>> transposeMatrix(
    std::vector<std::vector<double>> mat) {
  std::vector<std::vector<double>> transposed_m;
  for (int j = 0; j < mat[0].size(); j++) {
    std::vector<double> tmp;
    for (int i = 0; i < mat.size(); i++) {
      tmp.push_back(mat[i][j]);
    }
    transposed_m.push_back(tmp);
  }
  return transposed_m;
}

std::vector<std::vector<double>> invertMatrix(
    std::vector<std::vector<double>> mat) {
  // M ^ -1 = adj(M) / det(M)
  // adj(M) = transpose(cofactor(M))
  // Cij = (-1) ^ (i+j) det (Mij)
  double det = determinantOfMatrix(mat);
  // If matrix is not invertible, return an empty matrix.
  if (det == 0) {
    return std::vector<std::vector<double>>();
  }
  std::vector<std::vector<double>> inv_m;
  for (int i = 0; i < mat.size(); i++) {
    std::vector<double> tmp;
    for (int j = 0; j < mat.size(); j++) {
      tmp.push_back(determinantOfMatrix(getSubmatrix(mat, i, j)) *
                    pow(-1, i + j) / det);
    }
    inv_m.push_back(tmp);
  }
  inv_m = transposeMatrix(inv_m);
  return inv_m;
}

std::vector<std::vector<double>> getMatrixDotProduct(
    std::vector<std::vector<double>> mat_a,
    std::vector<std::vector<double>> mat_b) {
  // If given matrices are not valid for multiplication,
  // return an empty matrix.
  if (mat_a[0].size() != mat_b.size()) {
    return std::vector<std::vector<double>>();
  }

  std::vector<std::vector<double>> res;
  for (int r = 0; r < mat_a.size(); r++) {
    std::vector<double> tmp;
    for (int c = 0; c < mat_b[0].size(); c++) {
      double dot = 0.0;
      for (int i = 0; i < mat_a[0].size(); i++) {
        dot += mat_a[r][i] * mat_b[i][c];
      }
      tmp.push_back(dot);
    }
    res.push_back(tmp);
  }
  return res;
}

// Calculate the rotation matrix of the pitch, roll, and yaw angles.
static std::vector<std::vector<double>> getRotationMatrix(double x, double y,
                                                          double z) {
  x = toRadians(-x);
  y = toRadians(-y);
  z = toRadians(-z);
  std::vector<std::vector<double>> rz = {
      {cos(z), -sin(z), 0}, {sin(z), cos(z), 0}, {0, 0, 1}};
  std::vector<std::vector<double>> ry = {
      {cos(y), 0, sin(y)}, {0, 1, 0}, {-sin(y), 0, cos(y)}};
  std::vector<std::vector<double>> rx = {
      {1, 0, 0}, {0, cos(x), -sin(x)}, {0, sin(x), cos(x)}};
  std::vector<std::vector<double>> res = getMatrixDotProduct(ry, rx);
  return getMatrixDotProduct(rz, res);
}

// Calculate new Accelerometer values of the new rotation degrees.
static std::vector<double> calculateAcceleration(
    std::vector<std::vector<double>> current_rotation_matrix) {
  std::vector<std::vector<double>> gravityMatrix;
  gravityMatrix.push_back(kGravityVec);
  std::vector<double> acc = transposeMatrix(getMatrixDotProduct(
      current_rotation_matrix, transposeMatrix(gravityMatrix)))[0];
  return acc;
}

// Calculate new Magnetometer values of the new rotation degrees.
static std::vector<double> calculateMagnetometer(
    std::vector<std::vector<double>> current_rotation_matrix) {
  std::vector<std::vector<double>> magnetic_matrix;
  magnetic_matrix.push_back(kMagneticField);
  std::vector<double> mgn = transposeMatrix(getMatrixDotProduct(
      current_rotation_matrix, transposeMatrix(magnetic_matrix)))[0];
  return mgn;
}

// Convert rotation matrix to angular velocity numerator.
static std::vector<double> getAngularRotation(
    std::vector<std::vector<double>> mat) {
  double trace = 0;
  for (int i = 0; i < mat.size(); i++) {
    trace += mat[i][i];
  }
  double angle = acos((trace - 1) / 2.0);
  if (angle == 0) {
    return {0, 0, 0};
  }
  double factor = 1.0 / (2 * sin(angle));
  std::vector<double> axis = {mat[2][1] - mat[1][2], mat[0][2] - mat[2][0],
                              mat[1][0] - mat[0][1]};
  // Get angular velocity numerator
  for (int i = 0; i < 3; i++) {
    axis[i] *= factor;
    axis[i] *= angle;
  }
  return axis;
}

// Calculate new Gyroscope values relative to the new rotation degrees.
static std::vector<double> calculateGyroscope(
    double time_dif, std::vector<std::vector<double>> prior_rotation_matrix,
    std::vector<std::vector<double>> current_rotation_matrix) {
  std::vector<std::vector<double>> transitionMatrix = getMatrixDotProduct(
      prior_rotation_matrix, invertMatrix(current_rotation_matrix));
  std::vector<double> gyro = getAngularRotation(transitionMatrix);
  if (time_dif == 0) {
    return std::vector<double>({0, 0, 0});
  }
  for (int i = 0; i < 3; i++) {
    if (time_dif)
      gyro[i] /= time_dif;
    else
      gyro[i] = 0;
  }
  return gyro;
}
}  // namespace

SensorsSimulator::SensorsSimulator() {
  this->prior_rotation_matrix =
      std::vector<std::vector<double>>(3, std::vector<double>(3, 0));
  this->current_rotation_matrix = getRotationMatrix(0, 0, 0);
  timestamp = std::chrono::duration_cast<std::chrono::milliseconds>(
                  std::chrono::system_clock::now().time_since_epoch())
                  .count();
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
  double time_dif = (current_time - timestamp) * 1e-3;
  this->gyro_xyz = calculateGyroscope(time_dif, this->prior_rotation_matrix,
                                      this->current_rotation_matrix);
  this->timestamp = current_time;
}

// Get sensors data in string format to be passed as a message.
std::string SensorsSimulator::GetSensorsData() {
  std::string sensors_data;
  for (int i = 0; i < 3; i++) {
    sensors_data += std::to_string(acc_xyz[i]);
    sensors_data += ' ';
  }
  for (int i = 3; i < 6; i++) {
    sensors_data += std::to_string(mgn_xyz[i - 3]);
    sensors_data += ' ';
  }
  for (int i = 6; i < 9; i++) {
    sensors_data += std::to_string(gyro_xyz[i - 6]);
    sensors_data += ' ';
  }
  sensors_data.pop_back();
  return sensors_data;
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
