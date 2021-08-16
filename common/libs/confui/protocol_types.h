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
#include <string>
#include <vector>

#include <teeui/common_message_types.h>  // /system/teeui/libteeui/.../include

#include "common/libs/confui/packet_types.h"

namespace cuttlefish {
namespace confui {
// When you update this, please update all the utility functions
// in conf.cpp: e.g. ToString, etc
enum class ConfUiCmd : std::uint32_t {
  kUnknown = 100,
  kStart = 111,   // start rendering, send confirmation msg, & wait respond
  kStop = 112,    // start rendering, send confirmation msg, & wait respond
  kCliAck = 113,  // client acknowledged. "error:err_msg" or "success:command"
  kCliRespond = 114,  //  with "confirm" or "cancel"
  kAbort = 115,       // to abort the current session
  kSuspend = 116,     // to suspend, so do save the context
  kRestore = 117,
  kUserInputEvent = 200
};

std::string ToString(const ConfUiCmd& cmd);
std::string ToDebugString(const ConfUiCmd& cmd, const bool is_debug);
ConfUiCmd ToCmd(const std::string& cmd_str);
ConfUiCmd ToCmd(std::uint32_t i);

std::string ToString(const teeui::UIOption ui_opt);
std::optional<teeui::UIOption> ToUiOption(const std::string&);

struct UserResponse {
  using type = std::string;
  constexpr static const auto kConfirm = "user_confirm";
  constexpr static const auto kCancel = "user_cancel";
  constexpr static const auto kUnknown = "user_unknown";
};

struct ConfUiMessage {
  ConfUiMessage(const std::string& session_id, const ConfUiCmd type)
      : session_id_{session_id}, type_{type} {}
  virtual ~ConfUiMessage() = default;
  virtual std::string ToString() const;
  std::string session_id_;
  ConfUiCmd type_;  // cmd, which cmd? ack, response, etc
};

struct ConfUiAckMessage : public ConfUiMessage {
  ConfUiAckMessage(const std::string& session_id, const bool is_success,
                   const std::string& status)
      : ConfUiMessage{session_id, ConfUiCmd::kCliAck},
        is_success_(is_success),
        status_message_(status) {}
  virtual ~ConfUiAckMessage() = default;
  virtual std::string ToString() const;
  bool is_success_;
  std::string status_message_;
};

struct ConfUiStartMessage : public ConfUiMessage {
  ConfUiStartMessage(const std::string session_id,
                     const std::string& prompt_text = "",
                     const std::vector<std::uint8_t>& extra_data = {},
                     const std::string& locale = "C",
                     const std::vector<teeui::UIOption> ui_opts = {})
      : ConfUiMessage(session_id, ConfUiCmd::kStart),
        prompt_text_(prompt_text),
        extra_data_(extra_data),
        locale_(locale),
        ui_opts_(ui_opts) {}
  virtual ~ConfUiStartMessage() = default;
  virtual std::string ToString() const;
  std::string prompt_text_;
  std::vector<std::uint8_t> extra_data_;
  std::string locale_;
  std::vector<teeui::UIOption> ui_opts_;
};

// this one is to let the host know the user's choice
struct ConfUiUserSelectionMessage : public ConfUiMessage {
  ConfUiUserSelectionMessage(const std::string& session_id,
                             const UserResponse::type& response)
      : ConfUiMessage(session_id, ConfUiCmd::kUserInputEvent),
        response_(response) {}
  virtual ~ConfUiUserSelectionMessage() = default;
  virtual std::string ToString() const;
  UserResponse::type response_;
};

// the signed user response sent to the guest
struct ConfUiCliResponseMessage : public ConfUiMessage {
  ConfUiCliResponseMessage(const std::string& session_id,
                           const UserResponse::type& response,
                           const std::vector<std::uint8_t>& sign = {})
      : ConfUiMessage(session_id, ConfUiCmd::kUserInputEvent),
        response_(response),
        sign_(sign) {}
  virtual ~ConfUiCliResponseMessage() = default;
  virtual std::string ToString() const;
  UserResponse::type response_;     // plain format
  std::vector<std::uint8_t> sign_;  // signed format
};

}  // end of namespace confui
}  // end of namespace cuttlefish
