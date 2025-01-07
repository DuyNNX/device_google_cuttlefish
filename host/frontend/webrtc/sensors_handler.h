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

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/shared_select.h"
#include "host/frontend/webrtc/sensors_simulator.h"
#include "host/libs/config/config_constants.h"

namespace cuttlefish {
namespace webrtc_streaming {

struct SensorsHalBackend {
  SensorsHalBackend(SharedFD from_guest_fd, SharedFD to_guest_fd,
                    std::shared_ptr<SensorsSimulator> sensors_simulator);
  ~SensorsHalBackend();
  std::function<void(const Json::Value&)> GetRebootListener();

 private:
  void processHalRequest();
  void UpdateSensorHal(Json::Value& sensors_data);
  std::shared_ptr<SensorsSimulator> sensors_simulator_;
  std::atomic<bool> hal_activated_ = false;
  SharedFD read_;
  SharedFD write_;
  std::thread req_responder_thread_;
  std::thread data_reporter_thread_;
  int interval_ms_ = 1000;
  int enabled_mask_ = (1 << kAccelerationId) | (1 << kGyroscopeId) |
                      (1 << kMagneticId) | (1 << kUncalibGyroscopeId) |
                      (1 << kUncalibAccelerationId);
  const int kRxBufSize = 64;
};

struct SensorsHandler {
  SensorsHandler(SharedFD from_guest_fd, SharedFD to_guest_fd);
  ~SensorsHandler() = default;
  void HandleMessage(const double x, const double y, const double z);
  int Subscribe(std::function<void(const Json::Value&)> send_to_client);
  void UnSubscribe(int subscriber_id);
  std::shared_ptr<SensorsHalBackend> getSensorsHalBackend();

 private:
  void UpdateSensorUI(Json::Value& sensors_data);
  std::shared_ptr<SensorsSimulator> sensors_simulator_ =
      std::make_shared<SensorsSimulator>();
  std::shared_ptr<SensorsHalBackend> sensors_hal_backend_;
  std::unordered_map<int, std::function<void(const Json::Value&)>>
      client_channels_;
  int last_client_channel_id_ = -1;
  std::mutex subscribers_mtx_;
};

}  // namespace webrtc_streaming
}  // namespace cuttlefish
