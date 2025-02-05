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

namespace {
static constexpr int kUiSupportedSensorsMask =
    (1 << sensors::kAccelerationId) | (1 << sensors::kGyroscopeId) |
    (1 << sensors::kMagneticId) | (1 << sensors::kRotationVecId);
}  // namespace

SensorsHandler::SensorsHandler(SharedFD sensors_fd) {
  if (!sensors_fd->IsOpen()) {
    LOG(ERROR) << "Unable to connect sensors_simulator: "
               << sensors_fd->StrError();
  }
  sensors_channel_ = new sensors::SensorsChannel(sensors_fd, sensors_fd);
  RefreshSensors(0, 0, 0);
}

SensorsHandler::~SensorsHandler() {}

void SensorsHandler::RefreshSensors(const double x, const double y,
                                    const double z) {
  std::stringstream ss;
  ss << kUiSupportedSensorsMask << sensors::INNER_DELIM << x
     << sensors::INNER_DELIM << y << sensors::INNER_DELIM << z;
  auto message = ss.str();

  sensors_channel_->Send(message.data(), message.size());
  std::vector<char> rx_buf(128);
  sensors_channel_->Receive(rx_buf.data(), rx_buf.size());
  std::lock_guard<std::mutex> lock(cached_sensors_data_mtx_);
  cached_sensors_data_ = rx_buf.data();
}

// Get new sensor values and send them to client.
void SensorsHandler::HandleMessage(const double x, const double y, const double z) {
  RefreshSensors(x, y, z);
  UpdateSensorsUi();
}

int SensorsHandler::Subscribe(std::function<void(const uint8_t*, size_t)> send_to_client) {
  int subscriber_id = ++last_client_channel_id_;
  {
    std::lock_guard<std::mutex> lock(subscribers_mtx_);
    client_channels_[subscriber_id] = send_to_client;
  }

  // Send device's initial state to the new client.
  const uint8_t* message;
  size_t message_size;
  {
    std::lock_guard<std::mutex> lock(cached_sensors_data_mtx_);
    message = reinterpret_cast<const uint8_t*>(cached_sensors_data_.c_str());
    message_size = cached_sensors_data_.size();
  }
  send_to_client(message, message_size);

  return subscriber_id;
}

void SensorsHandler::UnSubscribe(int subscriber_id) {
  std::lock_guard<std::mutex> lock(subscribers_mtx_);
  client_channels_.erase(subscriber_id);
}

void SensorsHandler::UpdateSensorsUi() {
  const uint8_t* message;
  size_t message_size;
  {
    std::lock_guard<std::mutex> lock(cached_sensors_data_mtx_);
    message = reinterpret_cast<const uint8_t*>(cached_sensors_data_.c_str());
    message_size = cached_sensors_data_.size();
  }

  std::lock_guard<std::mutex> lock(subscribers_mtx_);
  for (auto itr = client_channels_.begin(); itr != client_channels_.end();
       itr++) {
    itr->second(message, message_size);
  }
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
