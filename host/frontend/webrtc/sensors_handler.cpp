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

SensorsHalBackend::SensorsHalBackend(
    SharedFD from_guest_fd, SharedFD to_guest_fd,
    std::shared_ptr<SensorsSimulator> sensors_simulator) {
  read_ = std::move(from_guest_fd);
  write_ = std::move(to_guest_fd);
  sensors_simulator_ = sensors_simulator;

  req_responder_thread_ = std::thread([this] {
    SharedFDSet read_set;
    while (true) {
      read_set.Set(read_);
      Select(&read_set, nullptr, nullptr, nullptr);
      if (read_set.IsSet(read_)) {
        processHalRequest();
      }
    }
  });

  data_reporter_thread_ = std::thread([this] {
    while (true) {
      if (hal_activated_) {
        auto sensors_data = sensors_simulator_->GetSensorsData();
        UpdateSensorHal(sensors_data);
      }
      std::this_thread::sleep_for(std::chrono::milliseconds(interval_ms_));
    }
  });
}

SensorsHalBackend::~SensorsHalBackend() {
  if (req_responder_thread_.joinable()) {
    req_responder_thread_.join();
  }
  if (data_reporter_thread_.joinable()) {
    data_reporter_thread_.join();
  }
}

void SensorsHalBackend::processHalRequest() {
  std::vector<char> rx_buf(kRxBufSize);
  auto bytes_read = read_->Read(rx_buf.data(), rx_buf.size());
  CHECK(bytes_read >= 0) << "Error in reading from the sensor HAL: "
                         << bytes_read;
  std::string s(rx_buf.data(), bytes_read);
  if (s == "list-sensors") {
    auto message = std::to_string(this->enabled_mask_) + "\n";
    WriteAll(write_, message.data(), message.size());
    hal_activated_ = true;
  }
}

void SensorsHalBackend::UpdateSensorHal(Json::Value& sensors_data) {
  for (int i = 0; i < sensors_lookup.size(); i++) {
    auto sensor_id = sensors_lookup[i].first;
    if (!(enabled_mask_ & (1 << sensor_id))) {
      continue;
    }
    auto sensor_name = sensors_lookup[i].second;
    if (!sensors_data.isMember(sensor_name)) {
      continue;
    }
    // Assemble the message to align with Goldfish's 3d sensor
    // data report format: <sensor_name>:<x>:<y>:<z>
    auto v = sensors_data[sensor_name];
    auto message = std::string(sensor_name) + ":";
    for (int j = 0; j < 3; j++) {
      message = message + v[0].asString() + ":";
    }
    message = message + "\n";
    WriteAll(write_, message.data(), message.size());
  }
}

std::function<bool(const Json::Value&)> SensorsHalBackend::GetRebootNotifier() {
  return [this](const Json::Value& msg) {
    if (msg["event"] == kBootloaderLoadedMessage && hal_activated_) {
      hal_activated_ = false;
    }
    return 0;
  };
}

SensorsHandler::SensorsHandler(SharedFD from_guest_fd, SharedFD to_guest_fd) {
  sensors_hal_backend_ = std::make_shared<SensorsHalBackend>(
      from_guest_fd, to_guest_fd, sensors_simulator_);
}

// Get new sensor values and send them to client.
void SensorsHandler::HandleMessage(const double x, const double y, const double z) {
  sensors_simulator_->RefreshSensors(x, y, z);
  auto sensors_data = sensors_simulator_->GetSensorsData();
  UpdateSensorUI(sensors_data);
}

int SensorsHandler::Subscribe(
    std::function<void(const Json::Value&)> send_to_client) {
  int subscriber_id = ++last_client_channel_id_;
  {
    std::lock_guard<std::mutex> lock(subscribers_mtx_);
    client_channels_[subscriber_id] = send_to_client;
  }

  // Send device's initial state to the new client.
  auto sensors_data = sensors_simulator_->GetSensorsData();
  send_to_client(sensors_data);

  return subscriber_id;
}

void SensorsHandler::UnSubscribe(int subscriber_id) {
  std::lock_guard<std::mutex> lock(subscribers_mtx_);
  client_channels_.erase(subscriber_id);
}

void SensorsHandler::UpdateSensorUI(Json::Value& sensors_data) {
  std::lock_guard<std::mutex> lock(subscribers_mtx_);
  for (auto itr = client_channels_.begin(); itr != client_channels_.end();
       itr++) {
    itr->second(sensors_data);
  }
}

std::shared_ptr<SensorsHalBackend> SensorsHandler::getSensorsHalBackend() {
  return sensors_hal_backend_;
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
