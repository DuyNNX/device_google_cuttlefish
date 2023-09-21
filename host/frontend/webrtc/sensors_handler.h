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

#include "host/frontend/webrtc/sensors_simulator.h"

#include <chrono>
#include <memory>
#include <mutex>
#include <thread>
#include <unordered_map>
#include <chrono> 

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {
namespace webrtc_streaming {
struct SensorsHandler {
  SensorsHandler(SharedFD sensors_in_fd, SharedFD sensors_out_fd);
  ~SensorsHandler();
  void HandleMessage(const double x, const double y, const double z);
  int Subscribe(std::function<void(const uint8_t*, size_t)> send_to_client);
  void UnSubscribe(int subscriber_id);

 private:
  void ActivateSensors(int sensors_mask);
  void UpdateHalSensors(std::string new_sensors_data);
  void UpdateSensors();
  SensorsSimulator* sensors_simulator_ = new SensorsSimulator();
  std::unordered_map<int, std::function<void(const uint8_t*, size_t)>> client_channels_;
  int last_client_channel_id_ = -1;
  std::mutex subscribers_mtx_;
  SharedFD sensors_in_fd_, sensors_out_fd_;
  std::chrono::steady_clock::time_point activation_timestamp_;
};
}  // namespace webrtc_streaming
}  // namespace cuttlefish
