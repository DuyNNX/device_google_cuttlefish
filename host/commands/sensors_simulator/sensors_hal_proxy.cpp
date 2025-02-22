/*
 * Copyright (C) 2025 The Android Open Source Project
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

#include "host/commands/sensors_simulator/sensors_hal_proxy.h"

#include <android-base/logging.h>

namespace cuttlefish {
namespace sensors {

namespace {
static constexpr char END_OF_MSG = '\n';
static constexpr SensorsMask kHostEnabledSensors =
    (1 << kAccelerationId) | (1 << kGyroscopeId) | (1 << kMagneticId);
static constexpr uint32_t kIntervalMs = 1000;

Result<std::string> SensorIdToName(int id) {
  switch (id) {
    case kAccelerationId:
      return "acceleration";
    case kGyroscopeId:
      return "gyroscope";
    case kMagneticId:
      return "magnetic";
    case kUncalibMagneticId:
      return "magnetic-uncalibrated";
    case kUncalibGyroscopeId:
      return "gyroscope-uncalibrated";
    case kUncalibAccelerationId:
      return "acceleration-uncalibrated";
    case kRotationVecId:
      return "rotation";
    default:
      return CF_ERR("Unsupported sensor id: " << id);
  }
}

Result<void> ProcessHalRequest(const SharedFD& read_fd,
                               const SharedFD& write_fd,
                               std::atomic<bool>& hal_activated) {
  std::vector<char> rx_buf(128);
  auto bytes_read = read_fd->Read(rx_buf.data(), rx_buf.size());
  CF_EXPECT(bytes_read >= 0, "Error in reading from the sensor HAL.");
  std::string s(rx_buf.data(), bytes_read);
  if (s.substr(0, 12) == "list-sensors") {
    auto message = std::to_string(kHostEnabledSensors) + END_OF_MSG;
    CF_EXPECT(WriteAll(write_fd, message.data(), message.size()) >= 0,
              "Error in writing to the sensor HAL.");
    hal_activated = true;
  }
  return {};
}

Result<void> UpdateSensorsHal(std::string& sensors_data,
                              const SharedFD& write_fd) {
  std::vector<std::string> reports;
  std::string report;
  std::stringstream ss(sensors_data);

  uint32_t mask = kHostEnabledSensors;
  int id = 0;
  while (mask) {
    if (mask & 1) {
      CF_EXPECT(static_cast<bool>(ss >> report));
      auto result = SensorIdToName(id);
      if (result.ok()) {
        reports.push_back(result.value() + INNER_DELIM + report + END_OF_MSG);
      }
    }
    id += 1;
    mask >>= 1;
  }
  for (auto r : reports) {
    CF_EXPECT(WriteAll(write_fd, r.data(), r.size()) >= 0,
              "Error in writing to the sensor HAL.");
  }
  return {};
}

}  // namespace

SensorsHalProxy::SensorsHalProxy(SharedFD read_fd, SharedFD write_fd,
                                 SensorsSimulator* sensors_simulator)
    : read_fd_(std::move(read_fd)),
      write_fd_(std::move(write_fd)),
      sensors_simulator_(sensors_simulator) {
  req_responder_thread_ = std::thread([this] {
    while (true) {
      auto result = ProcessHalRequest(read_fd_, write_fd_, hal_activated_);
      if (!result.ok()) {
        LOG(ERROR) << result.error().FormatForEnv();
      }
    }
  });
  data_reporter_thread_ = std::thread([this] {
    while (true) {
      if (hal_activated_) {
        auto sensors_data =
            sensors_simulator_->GetSensorsData(kHostEnabledSensors);
        auto result = UpdateSensorsHal(sensors_data, write_fd_);
        if (!result.ok()) {
          LOG(ERROR) << result.error().FormatForEnv();
        }
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(kIntervalMs));
    }
  });
}

}  // namespace sensors
}  // namespace cuttlefish