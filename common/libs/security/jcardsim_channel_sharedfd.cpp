/*
 * Copyright 2024 The Android Open Source Project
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

#include "common/libs/security/jcardsim_channel_sharedfd.h"

#include <android-base/logging.h>
#include "keymaster/android_keymaster_utils.h"

#include "common/libs/fs/shared_buf.h"

namespace cuttlefish {

SharedFdJcardsimChannel::SharedFdJcardsimChannel(SharedFD input,
                                                 SharedFD output)
    : input_(input), output_(output) {}

bool SharedFdJcardsimChannel::SendRequest(JcardsimCommand command,
                                          const std::vector<uint8_t>& message) {
  return SendMessage(command, false, message);
}

bool SharedFdJcardsimChannel::SendResponse(
    JcardsimCommand command, const std::vector<uint8_t>& message) {
  return SendMessage(command, true, message);
}

bool SharedFdJcardsimChannel::SendMessage(JcardsimCommand command,
                                          bool is_response,
                                          const std::vector<uint8_t>& message) {
  LOG(ERROR) << "Sending message with id: " << command;
  auto payload_size = message.size();
  LOG(ERROR) << "Sending message with id: " << command << " and size "
             << payload_size;
  auto to_send = CreateJcardsimMessage(command, is_response, payload_size);
  std::copy(message.begin(), message.end(), to_send->payload);
  //   message.Serialize(to_send->payload, to_send->payload + payload_size);
  auto write_size = payload_size + sizeof(JcardsimMessage);
  auto to_send_bytes = reinterpret_cast<const char*>(to_send.get());
  auto written = WriteAll(output_, to_send_bytes, write_size);
  if (written != write_size) {
    LOG(ERROR) << "Could not write Jcardsim Message: " << output_->StrError();
  }
  LOG(ERROR) << "SharedFdJcardsimChannel::SendMessage END ret: "
             << (written == write_size);
  return written == write_size;
}

ManagedJcardsimMessage SharedFdJcardsimChannel::ReceiveMessage() {
  struct JcardsimMessage message_header;
  auto read = ReadExactBinary(input_, &message_header);
  if (read != sizeof(JcardsimMessage)) {
    LOG(ERROR) << "Expected " << sizeof(JcardsimMessage) << ", received "
               << read;
    LOG(ERROR) << "Could not read jcardsim Message: " << input_->StrError();
    return {};
  }
  LOG(VERBOSE) << "Received message with id: " << message_header.cmd
               << " and size " << message_header.payload_size;
  auto message =
      CreateJcardsimMessage(message_header.cmd, message_header.is_response,
                            message_header.payload_size);
  auto message_bytes = reinterpret_cast<char*>(message->payload);
  read = ReadExact(input_, message_bytes, message->payload_size);
  if (read != message->payload_size) {
    LOG(ERROR) << "Could not read jcardsim Message: " << input_->StrError();
    return {};
  }
  return message;
}

}  // namespace cuttlefish
