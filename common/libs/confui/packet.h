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

#include <cstdint>
#include <optional>
#include <string>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>

#include "common/libs/confui/utils.h"
#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {
namespace confui {
namespace packet {

struct PayloadHeader {
  std::uint32_t payload_length_;
};

using BufferType = std::vector<std::uint8_t>;

// PayloadHeader + the byte size sent over the channel
using Payload = std::tuple<PayloadHeader, BufferType>;

// this is for short messages
constexpr const ssize_t kMaxPayloadLength = 1000;

using ConfUiPacketInfo = std::vector<std::vector<std::uint8_t>>;
struct ParsedPacket {
  std::string session_id_;
  std::string type_;
  ConfUiPacketInfo items_;
};

std::optional<ParsedPacket> ReadPayload(SharedFD s);

void AppendToBuffer(BufferType& buffer);
template <typename... Args>
void AppendToBuffer(BufferType& buffer, const std::vector<std::uint8_t>& first,
                    Args&&... args);
template <typename... Args>
void AppendToBuffer(BufferType& buffer, const std::string& first,
                    Args&&... args);

std::vector<int> MakeSizeHeader();
template <typename... Args>
std::vector<int> MakeSizeHeader(const std::vector<std::uint8_t>& first,
                                Args&&... args);
template <typename... Args>
std::vector<int> MakeSizeHeader(const std::string& first, Args&&... args);

// Use only this function to make a packet to send over the confirmation
// ui packet layer
template <typename... Args>
Payload ToPayload(const std::string& cmd_str, const std::string& session_id,
                  Args&&... args) {
  constexpr auto n_args = sizeof...(Args);
  std::stringstream ss;
  ss << ArgsToString(session_id, ":", cmd_str, ":", n_args, ":");
  // create size header
  std::vector<int> size_info = MakeSizeHeader(std::forward<Args>(args)...);
  for (const auto sz : size_info) {
    ss << sz << ":";
  }
  std::string header = ss.str();
  std::vector<std::uint8_t> payload_buffer{header.begin(), header.end()};
  AppendToBuffer(payload_buffer, std::forward<Args>(args)...);

  PayloadHeader ph;
  ph.payload_length_ = payload_buffer.size();
  return {ph, payload_buffer};
}

template <typename... Args>
bool WritePayload(SharedFD d, const std::string& cmd_str,
                  const std::string& session_id, Args&&... args) {
  if (!d->IsOpen()) {
    LOG(ERROR) << "file, socket, etc, is not open to write";
    return false;
  }
  auto [payload, data_to_send] =
      ToPayload(cmd_str, session_id, std::forward<Args>(args)...);

  auto nwrite =
      WriteAll(d, reinterpret_cast<const char*>(&payload), sizeof(payload));
  if (nwrite != sizeof(payload)) {
    return false;
  }
  nwrite = WriteAll(d, reinterpret_cast<const char*>(data_to_send.data()),
                    data_to_send.size());
  if (nwrite != data_to_send.size()) {
    return false;
  }
  return true;
}

template <typename... Args>
void AppendToBuffer(BufferType& buffer, const std::string& first,
                    Args&&... args) {
  buffer.insert(buffer.end(), first.begin(), first.end());
  AppendToBuffer(buffer, std::forward<Args>(args)...);
}

template <typename... Args>
void AppendToBuffer(BufferType& buffer, const std::vector<std::uint8_t>& first,
                    Args&&... args) {
  buffer.insert(buffer.end(), first.begin(), first.end());
  AppendToBuffer(buffer, std::forward<Args>(args)...);
}

template <typename... Args>
std::vector<int> MakeSizeHeader(const std::string& first, Args&&... args) {
  std::vector<int> lengths;
  lengths.emplace_back(first.length());
  std::vector<int> the_rest = MakeSizeHeader(std::forward<Args>(args)...);
  lengths.insert(lengths.end(), the_rest.begin(), the_rest.end());
  return lengths;
}

template <typename... Args>
std::vector<int> MakeSizeHeader(const std::vector<std::uint8_t>& first,
                                Args&&... args) {
  std::vector<int> lengths;
  lengths.emplace_back(first.size());
  std::vector<int> the_rest = MakeSizeHeader(std::forward<Args>(args)...);
  lengths.insert(lengths.end(), the_rest.begin(), the_rest.end());
  return lengths;
}

}  // end of namespace packet
}  // end of namespace confui
}  // end of namespace cuttlefish
