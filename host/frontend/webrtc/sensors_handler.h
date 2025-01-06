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
#include <mutex>
#include <thread>
#include <unordered_map>

#include <json/json.h>

#include "host/frontend/webrtc/sensors_simulator.h"

namespace cuttlefish {
namespace webrtc_streaming {

struct SensorsHandler {
  SensorsHandler();
  ~SensorsHandler();
  void HandleMessage(const double x, const double y, const double z);
  int Subscribe(std::function<void(const Json::Value&)> send_to_client);
  void UnSubscribe(int subscriber_id);

 private:
  void UpdateSensors();
  Json::Value BuildSensorsMessage();
  SensorsSimulator* sensors_simulator_ = new SensorsSimulator();
  std::unordered_map<int, std::function<void(const Json::Value&)>>
      client_channels_;
  int last_client_channel_id_ = -1;
  std::mutex subscribers_mtx_;
  static constexpr int kUiSupportedSensorsMask =
      (1 << kAccelerationId) | (1 << kGyroscopeId) | (1 << kMagneticId) |
      (1 << kRotationVecId);
};
}  // namespace webrtc_streaming
}  // namespace cuttlefish
