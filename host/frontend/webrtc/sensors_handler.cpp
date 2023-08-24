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

#include "host/frontend/webrtc/sensors_handler.h"

#include <android-base/logging.h>

#include <sstream>
#include <string>

namespace cuttlefish {
namespace webrtc_streaming {

SensorsHandler::SensorsHandler() {
  sensors_thread_ = std::thread([this]() { PeriodicallyUpdateSensors(); });
  sensors_thread_.detach();
}

SensorsHandler::~SensorsHandler() { sensors_thread_running_ = false; }

// Get new sensor values and send them to client.
void SensorsHandler::HandleMessage(const double x, const double y, const double z) {
  sensors_simulator_->RefreshSensors(x, y, z);
  sensors_changed_ = true;
}

int SensorsHandler::Subscribe(std::function<void(const uint8_t*, size_t)> send_to_client) {
  std::lock_guard<std::mutex> lock(subscribers_mtx_);
  int subscriber_id = ++last_client_channel_id_;
  client_channels_[subscriber_id] = send_to_client;

  // Send device's initial state to the new client.
  std::string new_sensors_data = sensors_simulator_->GetSensorsData();
  const uint8_t* message =
      reinterpret_cast<const uint8_t*>(new_sensors_data.c_str());
  client_channels_[subscriber_id](message, new_sensors_data.size());

  return subscriber_id;
}

void SensorsHandler::UnSubscribe(int subscriber_id) {
  std::lock_guard<std::mutex> lock(subscribers_mtx_);
  client_channels_.erase(subscriber_id);
}

void SensorsHandler::PeriodicallyUpdateSensors() {
  while (sensors_thread_running_) {
    std::this_thread::sleep_for(std::chrono::milliseconds(10));  // 100hz

    if (!sensors_changed_) {
      continue;
    }

    std::string new_sensors_data = sensors_simulator_->GetSensorsData();
    const uint8_t* message =
        reinterpret_cast<const uint8_t*>(new_sensors_data.c_str());
    std::lock_guard<std::mutex> lock(subscribers_mtx_);
    for (auto itr = client_channels_.begin(); itr != client_channels_.end(); itr++) {
      itr->second(message, new_sensors_data.size());
    }
    sensors_changed_ = false;
  }
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
