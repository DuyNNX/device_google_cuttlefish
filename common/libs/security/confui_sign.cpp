/*
 * Copyright 2022 The Android Open Source Project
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

#include "common/libs/security/confui_sign.h"

#include <android-base/logging.h>

#include "common/libs/fs/shared_buf.h"

namespace cuttlefish {
void ConfUiSignerImpl::Send(SharedFD output,
                            const confui::SignMessageError error,
                            const std::vector<std::uint8_t>& payload) {
  // this looks redudant but makes sure that the byte-length of
  // the payload size is guaranteed to be the same when it is received
  confui::SignRawMessage msg;
  msg.error_ = error;
  msg.payload_size_ = payload.size();
  auto n_written_err = WriteAllBinary(output, &(msg.error_));
  if (n_written_err != sizeof(msg.error_)) {
    sign_status_ |= kIO_Error;
    return;
  }
  auto n_written_payload_size = WriteAllBinary(output, &(msg.payload_size_));
  if (n_written_payload_size != sizeof(msg.payload_size_)) {
    sign_status_ |= kIO_Error;
    return;
  }
  const char* buf = reinterpret_cast<const char*>(payload.data());
  char* tmp = const_cast<char*>(buf);
  auto n_written_payload = WriteAll(output, tmp, payload.size());

  if (n_written_payload != msg.payload_size_) {
    sign_status_ |= kIO_Error;
  }
  return;
}

std::optional<confui::SignRawMessage> ConfUiSignerImpl::Receive(
    SharedFD input) {
  confui::SignRawMessage msg;

  auto n_read = ReadExactBinary(input, &(msg.error_));
  if (n_read != sizeof(msg.error_)) {
    sign_status_ |= kIO_Error;
  }
  if (msg.error_ != confui::SignMessageError::kOk) {
    sign_status_ |= kLogicError;
  }
  if (!IsOk()) {
    return std::nullopt;
  }

  n_read = ReadExactBinary(input, &(msg.payload_size_));
  if (n_read != sizeof(msg.payload_size_)) {
    sign_status_ |= kIO_Error;
    return std::nullopt;
  }

  std::vector<std::uint8_t> buffer(msg.payload_size_);
  char* buf_data = reinterpret_cast<char*>(buffer.data());
  n_read = ReadExact(input, buf_data, msg.payload_size_);
  if (n_read != msg.payload_size_) {
    sign_status_ |= kIO_Error;
    return std::nullopt;
  }
  msg.payload_.swap(buffer);
  return {msg};
}

std::optional<confui::SignRawMessage> ConfUiSignSender::Receive() {
  return impl_.Receive(server_fd_);
}

bool ConfUiSignSender::Send(const SignMessageError error,
                            const std::vector<std::uint8_t>& encoded_hmac) {
  if (!impl_.IsOk()) {
    return false;
  }
  impl_.Send(server_fd_, error, encoded_hmac);
  return impl_.IsOk();
}

bool ConfUiSignRequester::Request(const std::vector<std::uint8_t>& message) {
  impl_.Send(client_fd_, confui::SignMessageError::kOk, message);
  return impl_.IsOk();
}

std::optional<confui::SignRawMessage> ConfUiSignRequester::Receive() {
  if (!impl_.IsOk()) {
    return std::nullopt;
  }
  return impl_.Receive(client_fd_);
}
}  // namespace cuttlefish
