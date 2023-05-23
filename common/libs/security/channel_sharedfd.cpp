/*
 * Copyright 2020 The Android Open Source Project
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

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"

#include "common/libs/security/channel_sharedfd.h"

namespace cuttlefish {
namespace secure_env {

SharedFdChannel::SharedFdChannel(SharedFD input, SharedFD output)
    : input_(std::move(input)), output_(std::move(output)) {}

bool SharedFdChannel::SendRequest(uint32_t command, void* message, size_t message_size) {
  return SendMessage(command, false, message, message_size);
}

bool SharedFdChannel::SendResponse(uint32_t command, void* message, size_t message_size) {
  return SendMessage(command, true, message, message_size);
}

ManagedMessage SharedFdChannel::ReceiveMessage() {
  struct RawMessage message_header;
  auto read = ReadExactBinary(input_, &message_header);
  if (read != sizeof(RawMessage)) {
    LOG(ERROR) << "Expected " << sizeof(RawMessage) << ", received " << read;
    LOG(ERROR) << "Could not read message: " << input_->StrError();
    return {};
  }
  LOG(DEBUG) << "Received message with id: " << message_header.cmd;
  auto message = CreateMessage(message_header.cmd, message_header.is_response,
                               message_header.payload_size);
  auto message_bytes = reinterpret_cast<char*>(message->payload);
  read = ReadExact(input_, message_bytes, message->payload_size);
  if (read != message->payload_size) {
    LOG(ERROR) << "Could not read message: " << input_->StrError();
    return {};
  }
  return message;
}

bool SharedFdChannel::SendMessage(uint32_t command, bool response,
                                  void* message, size_t message_size) {
  auto to_send = CreateMessage(command, response, message_size);
  memcpy(to_send->payload, message, message_size);
  auto write_size = sizeof(RawMessage) + message_size;
  auto to_send_bytes = reinterpret_cast<const char*>(to_send.get());
  auto written = WriteAll(output_, to_send_bytes, write_size);
  if (written == -1) {
    LOG(ERROR) << "Could not write message: " << output_->StrError();
  }
  return written == write_size;
}

}  // namespace secure_env
}  // namespace cuttlefish