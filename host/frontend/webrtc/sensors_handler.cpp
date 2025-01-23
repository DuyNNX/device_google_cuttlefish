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

#include <sstream>
#include <string>

#include <android-base/logging.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {
namespace webrtc_streaming {

SensorsHandler::SensorsHandler() {}

SensorsHandler::~SensorsHandler() {}

bool SensorsHandler::RefreshSensors(const double x, const double y,
                                    const double z) {
  std::string socket_name = "sensors_simulator";
  auto client_socket = cuttlefish::SharedFD::SocketLocalClient(
      socket_name.c_str(), /* abstract */ true, SOCK_STREAM);
  std::stringstream message;
  message << kUiSupportedSensorsMask << ":" << x << ":" << y << ":" << z;
  if (!SendAll(client_socket, message.str())) {
    return false;
  }
  std::string rx_buf;
  ReadAll(client_socket, &rx_buf);
  std::lock_guard<std::mutex> lock(sensors_data_mtx_);
  cached_sensors_data_ = rx_buf;
  return true;
}

// Get new sensor values and send them to client.
void SensorsHandler::HandleMessage(const double x, const double y, const double z) {
  RefreshSensors(x, y, z);
  UpdateSensors();
}

int SensorsHandler::Subscribe(std::function<void(const uint8_t*, size_t)> send_to_client) {
  int subscriber_id = ++last_client_channel_id_;
  {
    std::lock_guard<std::mutex> lock(subscribers_mtx_);
    client_channels_[subscriber_id] = send_to_client;
  }

  // Send device's initial state to the new client.
  const uint8_t* message =
      reinterpret_cast<const uint8_t*>(cached_sensors_data_.c_str());
  send_to_client(message, cached_sensors_data_.size());

  return subscriber_id;
}

void SensorsHandler::UnSubscribe(int subscriber_id) {
  std::lock_guard<std::mutex> lock(subscribers_mtx_);
  client_channels_.erase(subscriber_id);
}

void SensorsHandler::UpdateSensors() {
  const uint8_t* message =
      reinterpret_cast<const uint8_t*>(cached_sensors_data_.c_str());
  std::lock_guard<std::mutex> lock(subscribers_mtx_);
  for (auto itr = client_channels_.begin(); itr != client_channels_.end();
       itr++) {
    itr->second(message, cached_sensors_data_.size());
  }
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
