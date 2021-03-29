//
// Copyright (C) 2021 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "common/libs/confui/packet.h"

#include <algorithm>
#include <iostream>

#include <android-base/logging.h>

#include "common/libs/confui/protocol.h"
#include "common/libs/confui/utils.h"
#include "common/libs/fs/shared_buf.h"

namespace cuttlefish {
namespace confui {
namespace packet {
ConfUiMessage PayloadToConfUiMessage(const std::string& str_to_parse) {
  auto tokens = Tokenize(str_to_parse, ":");
  if (tokens.size() < 3) {
    FATAL_("PayloadToConfUiMessage takes \"", str_to_parse,
           "\" and does not have 3 tokens");
  }
  std::string msg;
  std::for_each(tokens.begin() + 2, tokens.end() - 1,
                [&msg](auto& token) { msg.append(token + ":"); });
  msg.append(*tokens.rbegin());
  return {tokens[0], tokens[1], msg};
}

template <typename... Args>
PayloadPair ToPayload(const ConfUiCmd cmd, const std::string& session_id,
                      Args&&... args) {
  std::string cmd_str = ToString(cmd);
  std::string msg =
      ArgsToString(session_id, ":", cmd_str, ":", std::forward<Args>(args)...);
  Payload b;
  b.payload_length_ = msg.size();
  return {b, msg};
}

template <typename Dest, typename Fn, typename... Args>
bool WritePayload2(Dest d, Fn&& handle_write_error, const ConfUiCmd cmd,
                   const std::string& session_id, Args&&... args) {
  if (!d->IsOpen()) {
    LOG(ERROR) << "file, socket, etc, is not open to write";
    return false;
  }
  auto [payload, msg] = ToPayload(cmd, session_id, std::forward<Args>(args)...);

  auto nwrite =
      WriteAll(d, reinterpret_cast<const char*>(&payload), sizeof(payload));
  if (nwrite != sizeof(payload)) {
    return handle_write_error(nwrite);
  }
  nwrite = cuttlefish::WriteAll(d, msg.c_str(), msg.size());
  if (nwrite != msg.size()) {
    return handle_write_error(nwrite);
  }
  return true;
}

template <typename Dest, typename... Args>
bool WritePayload(Dest d, const ConfUiCmd cmd, const std::string& session_id,
                  Args&&... args) {
  auto handle_write_error = [](const int n) -> bool {
    std::cout << "Error Occurs in WritePayload. wrote " << n << " bytes."
              << std::endl;
    exit(2);
    return false;
  };
  return WritePayload2(d, handle_write_error, cmd, session_id,
                       std::forward<Args>(args)...);
}

template <typename Source, typename Fn>
std::optional<ConfUiMessage> ReadPayload(Source&& s, Fn&& handle_read_error) {
  // reusable, null-terminated, dynamically allocated C string
  static char* buf = nullptr;
  static uint32_t buffer_length = 0;
  if (!s->IsOpen()) {
    LOG(ERROR) << "file, socket, etc, is not open to read";
    return std::nullopt;
  }
  Payload p;
  auto nread = cuttlefish::ReadExact(s, reinterpret_cast<char*>(&p), sizeof(p));

  if (nread != sizeof(p)) {
    handle_read_error(nread);
    return std::nullopt;
  }
  if (p.payload_length_ == 0) {
    return {{SESSION_ANY, ToString(ConfUiCmd::kUnknown), std::string{""}}};
  }
  if (p.payload_length_ >= buffer_length) {
    delete[] buf;
    buf = new char[p.payload_length_ + 1];
    buffer_length = p.payload_length_ + 1;
  }
  buf[p.payload_length_] = 0;  // null terminate this string
  nread = cuttlefish::ReadExact(s, buf, p.payload_length_);
  if (nread != p.payload_length_) {
    handle_read_error(nread);
    return std::nullopt;
  }
  std::string msg_to_parse{buf};
  auto [session_id, type, contents] = PayloadToConfUiMessage(msg_to_parse);
  return {{session_id, type, contents}};
}

template <typename Source>
std::optional<ConfUiMessage> ReadPayload(Source&& s) {
  auto handle_read_error = [](const int n) -> bool {
    std::cout << "Error Occurs in ReadPayload, read " << n << " bytes"
              << std::endl;
    exit(2);
    return false;
  };
  return ReadPayload(std::forward<Source>(s), handle_read_error);
}

std::optional<ConfUiMessage> RecvConfUiMsg(
    SharedFD fd, std::function<bool(ssize_t)> error_handler) {
  return ReadPayload(fd, error_handler);
}

bool SendCmd(SharedFD fd, std::function<bool(ssize_t)> error_handler,
             const std::string& session_id, ConfUiCmd cmd,
             const std::string& additional_info) {
  return WritePayload2(fd, error_handler, cmd, session_id, additional_info);
}

bool SendAck(SharedFD fd, std::function<bool(ssize_t)> error_handler,
             const std::string& session_id, const bool is_success,
             const std::string& additional_info) {
  return WritePayload2(fd, error_handler, ConfUiCmd::kCliAck, session_id,
                       ToCliAckMessage(is_success, additional_info));
}

bool SendResponse(SharedFD fd, std::function<bool(ssize_t)> error_handler,
                  const std::string& session_id,
                  const std::string& additional_info) {
  return WritePayload2(fd, error_handler, ConfUiCmd::kCliRespond, session_id,
                       additional_info);
}
}  // end of namespace packet
}  // end of namespace confui
}  // end of namespace cuttlefish
