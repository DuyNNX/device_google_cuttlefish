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

#pragma once

/**
 * confirmation UI host and guest common utility
 *
 */
#include <algorithm>
#include <cstdint>
#include <cstring>
#include <iostream>
#include <map>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

#include <android-base/logging.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {
template <typename T>
constexpr typename std::underlying_type_t<T> Enum2Base(T t) {
  return static_cast<typename std::underlying_type_t<T>>(t);
}

}  // end of namespace cuttlefish

namespace cuttlefish {
namespace confui {
// make t... to a single string
template <typename... T>
std::string ArgsToString(T&&... t) {
  std::stringstream ss;
  // without redundant static_cast, clang front-end will complain
  // the folded expression is an "unused value"
  static_cast<void>((ss << ... << std::forward<T>(t)));
  return ss.str();
}

enum class ConfUiCmd : std::uint32_t {
  kUnknown = 100,
  kStart = 111,   // start rendering, send confirmation msg, & wait respond
  kStop = 112,    // start rendering, send confirmation msg, & wait respond
  kCliAck = 113,  // client acknowledged. "error:err_msg" or "success:command"
  kCliRespond = 114,  //  with "confirm" or "cancel"
  kAbort = 115,       // to abort the current session
  kSuspend = 116,     // to suspend, so do save the context
  kRestore = 117
};

std::string ToCliAckErrorMsg(const std::string& message);
std::string ToCliAckSuccessMsg(const std::string& message);

std::string ToString(const ConfUiCmd& cmd);
ConfUiCmd ToCmd(int i);

template <typename... Args>
std::string ToConLog(Args&&... args) {
  return ArgsToString("ConfUI: ", std::forward<Args>(args)...);
}

#define DEFINE_CONFUI_LOG_FUNC(NAME)                    \
  template <typename... Args>                           \
  void NAME##_(Args&&... args) {                        \
    LOG(NAME) << ToConLog(std::forward<Args>(args)...); \
  }

DEFINE_CONFUI_LOG_FUNC(FATAL)
DEFINE_CONFUI_LOG_FUNC(ERROR)
DEFINE_CONFUI_LOG_FUNC(WARNING)
DEFINE_CONFUI_LOG_FUNC(DEBUG)
DEFINE_CONFUI_LOG_FUNC(INFO)
DEFINE_CONFUI_LOG_FUNC(VERBOSE)

}  // end of namespace confui
}  // end of namespace cuttlefish

namespace cuttlefish {
namespace confui {
namespace packet {
/*
 * for communication between Confirmation UI guest and host.
 *
 * Payload is actually the header. When we send/recv, besides Payload,
 * the "payload_length_" bytes should be additionally sent/recv'ed.
 *
 * For algorithm's sake, the payload_length_ bytes is stored in a
 * static local buffer (dynamically allocated).
 *
 * The payload is assumed to be a text (e.g. std::string)
 * The WritePayload{,2} will create the string. When read, however,
 * the receiver should parse it
 */
struct Payload {
  uint32_t cmd_ : 8 * (sizeof(uint32_t) - sizeof(bool));
  bool is_response_ : sizeof(bool);
  std::uint32_t payload_length_;
  std::uint8_t payload_[0];
};

// Payload + the message actually being sent
using PayloadPair = std::tuple<Payload, std::string>;

template <typename... Args>
PayloadPair ToPayload(const uint32_t cmd, const bool flag, Args&&... args) {
  std::string msg = ArgsToString(std::forward<Args>(args)...);
  Payload b;
  b.cmd_ = cmd;
  b.payload_length_ = msg.size();
  b.is_response_ = flag;
  return {b, msg};
}

template <typename Dest, typename Fn, typename... Args>
bool WritePayload2(Dest d, Fn&& handle_write_error, const std::uint32_t cmd,
                   const bool flag, Args&&... args) {
  if (!d->IsOpen()) {
    LOG(ERROR) << "file, socket, etc, is not open to write";
    return false;
  }
  auto [payload, msg] = ToPayload(cmd, flag, std::forward<Args>(args)...);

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
bool WritePayload(Dest d, const std::uint32_t cmd, const bool flag,
                  Args&&... args) {
  auto handle_write_error = [](const int n) -> bool {
    std::cout << "Error Occurs in WritePayload. wrote " << n << " bytes."
              << std::endl;
    exit(2);
    return false;
  };
  return WritePayload2(d, handle_write_error, cmd, flag,
                       std::forward<Args>(args)...);
}

template <typename Source, typename Fn>
std::optional<PayloadPair> ReadPayload(Source&& s, Fn&& handle_read_error) {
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
    return {{p, std::string{""}}};
  }
  if (p.payload_length_ >= buffer_length) {
    delete[] buf;
    buf = new char[p.payload_length_ + 1];
    buffer_length = p.payload_length_ + 1;
  }
  buf[p.payload_length_] = 0;  // null terminate this string
  nread = cuttlefish::ReadExact(s, buf, p.payload_length_);
  std::string msg{buf};
  if (nread != p.payload_length_) {
    handle_read_error(nread);
    return std::nullopt;
  }
  return {{p, msg}};
}

template <typename Source>
std::optional<PayloadPair> ReadPayload(Source&& s) {
  auto handle_read_error = [](const int n) -> bool {
    std::cout << "Error Occurs in ReadPayload, read " << n << " bytes"
              << std::endl;
    exit(2);
    return false;
  };
  return ReadPayload(std::forward<Source>(s), handle_read_error);
}
}  // end of namespace packet
}  // end of namespace confui
}  // end of namespace cuttlefish
