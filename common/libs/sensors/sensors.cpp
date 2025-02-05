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

#include "common/libs/sensors/sensors.h"

namespace cuttlefish {
namespace sensors {

SensorsChannel::SensorsChannel(SharedFD input, SharedFD output)
    : channel_(input, output) {};

int SensorsChannel::Send(const void* msg, int size) {
  auto message_result = transport::CreateMessage(0, size);
  if (!message_result.ok()) {
    LOG(ERROR) << "Failed to allocate message with size: " << size << " bytes. "
               << "Error message: " << message_result.error().Message();
    return -1;
  }

  auto message = std::move(message_result.value());
  std::memcpy(message->payload, msg, size);

  auto send_result = channel_.SendRequest(*message);
  if (!send_result.ok()) {
    LOG(ERROR) << "Failed to send message with size: " << size << " bytes. "
               << "Error message: " << send_result.error().Message();
    return -1;
  }

  return size;
}

int SensorsChannel::Receive(void* msg, int max_size) {
  auto receive_result = channel_.ReceiveMessage();
  if (!receive_result.ok()) {
    LOG(ERROR) << "Failed to receive message. "
               << "Error message: " << receive_result.error().Message();
    return -1;
  }

  auto message = std::move(receive_result.value());
  if (message->payload_size > max_size) {
    LOG(ERROR) << "Received message size is " << message->payload_size
               << ", maximum supported size is " << max_size;
    return -1;
  }

  std::memcpy(msg, message->payload, message->payload_size);

  return message->payload_size;
}

}  // namespace sensors
}  // namespace cuttlefish