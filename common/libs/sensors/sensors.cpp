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

SensorsChannel::SensorsChannel(SharedFD input, SharedFD output)
    : channel_(input, output) {};

int SensorsChannel::Send(const void* msg, int size) {
  auto message = CF_EXPECT(transport::CreateMessage(0, size))
      << "Failed to allocate message with size: " << size << " bytes.";
  std::memcpy(message->payload, msg, size);

  CF_EXPECT(channel_.SendRequest(*message))
      << "Failed to send message with size: " << size << " bytes.";

  return size;
}

int SensorsChannel::Receive(void* msg, int max_size) {
  auto message = CF_EXPECT(channel_.ReceiveMessage())
      << "Failed to receive message.";

  CF_EXPECT(message->payload_size <= max_size)
      << "Received message size is " << message->payload_size
      << ", maximum supported size is " << max_size;

  std::memcpy(msg, message->payload, message->payload_size);

  return message->payload_size;
}

}  // namespace cuttlefish