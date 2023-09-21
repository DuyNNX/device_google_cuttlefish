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
#include <ctime>
#include <algorithm>
// #include "host/frontend/webrtc_operator/utils.h"


namespace {
std::vector<std::string> SplitString(std::string s, char indicator) {
  std::vector<std::string> ret;
  std::string current = "";
  for (int i = 0; i < s.size(); i++) {
    if (s[i] == indicator) {
      ret.push_back(current);
      current = "";
    } else {
      current += s[i];
    }
  }
  if (current != "") {
    ret.push_back(current);
  }

  return ret;
}

}  // namespace
namespace cuttlefish {
namespace webrtc_streaming {

SensorsHandler::SensorsHandler(SharedFD sensors_in_fd, SharedFD sensors_out_fd)
    : sensors_in_fd_(sensors_in_fd), sensors_out_fd_(sensors_out_fd) {}

SensorsHandler::~SensorsHandler() {}

void SensorsHandler::ActivateSensors(int sensors_mask){
  char buff[64] = {};
  auto bytes_read = sensors_out_fd_->Read(&buff, 63);
  // int result = sensors_out_fd_->Recv(&buff, 0, 0);
  if (bytes_read  < 0) {
    LOG(ERROR) << "Sensor HAL activation error: " << strerror(errno);
    return;
  }
  LOG(INFO) << "Sensor activation message received: " << buff;
  LOG(INFO) << "Bytes read " << bytes_read << '\n';
  // TODO: this should be the guest's timestamp not ours
  activation_timestamp_ = std::chrono::high_resolution_clock::now();
  
  // Sensors mask, sampling frequency, and max latency
  std::string registration_info = " " + std::to_string(sensors_mask) + "\n";
  const uint8_t* registration_message =
      reinterpret_cast<const uint8_t*>(registration_info.c_str());
  sensors_in_fd_->Write(registration_message, registration_info.size());

  for(int i = 0; i < 3; i ++){
    std::string batch_info = std::to_string(i) + " 50 0.2\n";
    const uint8_t* batch_message =
      reinterpret_cast<const uint8_t*>(batch_info.c_str());
    sensors_in_fd_->Write(batch_message, batch_info.size());
  }
  LOG(INFO) << "I sent info";
}

// Get new sensor values and send them to client.
void SensorsHandler::HandleMessage(const double x, const double y, const double z) {
  sensors_simulator_->RefreshSensors(x, y, z);
  UpdateSensors();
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

  // TODO: there should be another trigger to this, reading from out and then sending this signal?
  ActivateSensors((1 << 3) - 1);

  return subscriber_id;
}

void SensorsHandler::UnSubscribe(int subscriber_id) {
  std::lock_guard<std::mutex> lock(subscribers_mtx_);
  client_channels_.erase(subscriber_id);
}

void SensorsHandler::UpdateHalSensors(std::string new_sensors_data) {
  auto sensors_data_separated = SplitString(new_sensors_data, '\n');
  CHECK_EQ(sensors_data_separated.size(), 4);

  auto timestamp = ( std::chrono::high_resolution_clock::now() - activation_timestamp_).count();
  std::string timestamp_str = std::to_string(timestamp);
  std::string message_str;

  // Send messages in the format of: sensor handle, timestamp, data.
  for (int i = 1; i < 4; i++) {
    message_str = std::to_string((i - 1));

    message_str += " " + timestamp_str + " " + sensors_data_separated[i] + "\n";
    const uint8_t* message =
        reinterpret_cast<const uint8_t*>(message_str.c_str());
    sensors_in_fd_->Write(message, message_str.size());
  }
}

void SensorsHandler::UpdateSensors() {
  std::string new_sensors_data = sensors_simulator_->GetSensorsData();
  UpdateHalSensors(new_sensors_data);
  std::replace(new_sensors_data.begin(), new_sensors_data.end(), '\n', ' ');
  const uint8_t* message =
      reinterpret_cast<const uint8_t*>(new_sensors_data.c_str());
  for (auto itr = client_channels_.begin(); itr != client_channels_.end();
       itr++) {
    std::lock_guard<std::mutex> lock(subscribers_mtx_);
    itr->second(message, new_sensors_data.size());
  }
}
}  // namespace webrtc_streaming
}  // namespace cuttlefish
