/*
 * Copyright (C) 2021 The Android Open Source Project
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

#include "wmediumd_api_protocol.h"

#include <android-base/logging.h>
#include <android-base/strings.h>

#include <cstdlib>
#include <iostream>
#include <string>
#include <vector>

#include "common/libs/fs/shared_buf.h"

template <class T>
static void AppendBinaryRepresentation(std::string& buf, const T& data) {
  std::copy(reinterpret_cast<const char*>(&data),
            reinterpret_cast<const char*>(&data) + sizeof(T),
            std::back_inserter(buf));
}

namespace cuttlefish {

void WmediumdMessage::Serialize(std::string& buf) const {
  buf.clear();
  AppendBinaryRepresentation(buf, type_);

  std::string body;
  this->SerializeBody(body);

  AppendBinaryRepresentation(buf, (uint32_t)body.size());

  std::copy(std::begin(body), std::end(body), std::back_inserter(buf));
}

WmediumdMessage WmediumdMessage::ParseHeader(const std::string& buf) {
  if (buf.size() < sizeof(uint32_t) * 2) {
    LOG(ERROR) << "error: cannot parse message: length is less than "
               << sizeof(uint32_t) * 2;
    return WmediumdMessage(WmediumdMessageType::kInvalid);
  }

  uint32_t type = *reinterpret_cast<const uint32_t*>(buf.c_str());

  WmediumdMessage result(static_cast<WmediumdMessageType>(type));

  return result;
}

WmediumdMessage WmediumdMessage::SendMessage(SharedFD& sock) const {
  std::string buf;

  Serialize(buf);

  auto sendResult = SendAll(sock, buf);

  if (!sendResult) {
    LOG(ERROR) << "sendmessage failed: " << sock->StrError();
    return WmediumdMessage(WmediumdMessageType::kInvalid);
  }

  char b[8];
  sock->Read(b, 8);

  auto result = WmediumdMessage::ParseHeader(std::string(b, 8));

  return result;
}

void WmediumdMessageSetControl::SerializeBody(std::string& buf) const {
  AppendBinaryRepresentation(buf, flags_);
}

WmediumdMessageSetSnr::WmediumdMessageSetSnr(const std::string& node1,
                                             const std::string& node2,
                                             uint8_t snr)
    : WmediumdMessage(WmediumdMessageType::kSetSnr) {
  auto splitted_mac1 = android::base::Split(node1, ":");
  auto splitted_mac2 = android::base::Split(node2, ":");

  if (splitted_mac1.size() != 6) return;
  if (splitted_mac2.size() != 6) return;

  for (int i = 0; i < 6; i++) {
    node1_mac_[i] = (uint8_t)strtol(splitted_mac1[i].c_str(), NULL, 16);
    node2_mac_[i] = (uint8_t)strtol(splitted_mac2[i].c_str(), NULL, 16);
  }

  snr_ = snr;
}

void WmediumdMessageSetSnr::SerializeBody(std::string& buf) const {
  std::copy(node1_mac_, node1_mac_ + 6, std::back_inserter(buf));
  std::copy(node2_mac_, node2_mac_ + 6, std::back_inserter(buf));
  buf.push_back(snr_);
}

void WmediumdMessageReloadConfig::SerializeBody(std::string& buf) const {
  buf.push_back(0);
  std::copy(std::begin(configPath_), std::end(configPath_),
            std::back_inserter(buf));
  buf.push_back('\0');
}

void WmediumdMessageReloadCurrentConfig::SerializeBody(std::string& buf) const {
  buf.push_back(1);
}

}  // namespace cuttlefish
