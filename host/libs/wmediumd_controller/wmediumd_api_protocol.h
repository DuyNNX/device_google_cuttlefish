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

#pragma once

#include <cstdint>
#include <memory>
#include <string>

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

enum class WmediumdMessageType : uint32_t {
  kInvalid = 0,
  kAck = 1,
  kRegister = 2,
  kUnregister = 3,
  kNetlink = 4,
  kSetControl = 5,
  kTxStart = 6,
  kGetNodes = 7,
  kSetSnr = 8,
  kReloadConfig = 9,
};

class WmediumdMessage {
 public:
  virtual ~WmediumdMessage() {}
  static std::unique_ptr<WmediumdMessage> Parse(const std::string& buf);

  WmediumdMessage(WmediumdMessageType type) { type_ = type; }
  void Serialize(std::string& buf) const;
  std::unique_ptr<WmediumdMessage> SendMessage(SharedFD& sock) const;
  WmediumdMessageType Type() const { return type_; }

 protected:
  virtual void SerializeBody(std::string&) const {};
  void SerializeType(std::string& buf) const;

 private:
  WmediumdMessageType type_;
};

class WmediumdMessageAck : public WmediumdMessage {
 public:
  WmediumdMessageAck() : WmediumdMessage(WmediumdMessageType::kAck) {}
};

class WmediumdMessageSetControl : public WmediumdMessage {
 public:
  WmediumdMessageSetControl(uint32_t flags)
      : WmediumdMessage(WmediumdMessageType::kSetControl), flags_(flags) {}
  virtual void SerializeBody(std::string& out) const override;

 private:
  uint32_t flags_;
};

class WmediumdMessageSetSnr : public WmediumdMessage {
 public:
  WmediumdMessageSetSnr(const std::string& node1, const std::string& node2,
                        uint8_t snr);
  virtual void SerializeBody(std::string& out) const override;

 private:
  uint8_t node1_mac_[6];
  uint8_t node2_mac_[6];
  uint8_t snr_;
};

class WmediumdMessageReloadConfig : public WmediumdMessage {
 public:
  WmediumdMessageReloadConfig()
      : WmediumdMessage(WmediumdMessageType::kReloadConfig),
        reloadCurrentConfig_(true),
        configPath_("") {}
  WmediumdMessageReloadConfig(const std::string& configPath)
      : WmediumdMessage(WmediumdMessageType::kReloadConfig),
        reloadCurrentConfig_(false),
        configPath_(configPath) {}
  virtual void SerializeBody(std::string& out) const override;

 private:
  bool reloadCurrentConfig_;
  std::string configPath_;
};

}  // namespace cuttlefish
