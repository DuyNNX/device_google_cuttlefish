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
#include <tuple>

#include <teeui/common_message_types.h>  // /system/teeui/libteeui/.../include

#include "common/libs/confui/packet.h"
#include "common/libs/fs/shared_fd.h"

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

struct UserResponse {
  using type = std::string;
  constexpr static const auto kConfirm = "user_confirm";
  constexpr static const auto kCancel = "user_cancel";
  constexpr static const auto kUnknown = "user_unknown";
};

// invalid/ignored session id
constexpr char SESSION_ANY[] = "";

std::string ToCliAckMessage(const bool is_success, const std::string& message);
std::string ToCliAckErrorMsg(const std::string& message);
std::string ToCliAckSuccessMsg(const std::string& message);

using ConfUiMsgInfo = std::vector<std::vector<std::uint8_t>>;

struct ConfUiMessage {
  std::string session_id_;
  std::string type_;  // cmd, which cmd? ack, response, etc
  ConfUiMsgInfo msg_;
};
std::string ToString(const ConfUiMessage& msg);

// messages parsed from ConfUiMessage::msg_
struct ConfUiAckMessage {
  std::string session_id_;
  bool is_success_;
  std::string status_message_;
};

std::string ToString(const teeui::UIOption ui_opt);
std::optional<teeui::UIOption> ToUiOption(const std::string&);

struct ConfUiStartMessage {
  std::string session_id_;
  std::string prompt_text_;
  std::vector<std::uint8_t> extra_data_;
  std::string locale_;
  std::vector<teeui::UIOption> ui_opts_;
};

/*
 * received confirmation UI message on the guest could be abort or
 * ack/response. Thus, the guest APIs should call RecvConfUiMsg(fd),
 * see which is it, and then use Into*(conf_ui_message) to
 * parse & use it.
 *
 */
std::optional<ConfUiMessage> RecvConfUiMsg(const std::string& session_id,
                                           SharedFD fd);
std::optional<ConfUiAckMessage> IntoCliAckCmd(const ConfUiMessage& message);
std::optional<ConfUiStartMessage> IntoStartCmd(const ConfUiMessage& message);

bool SendAck(SharedFD fd, const std::string& session_id, const bool is_success,
             const std::string& status_message);
bool SendResponse(SharedFD fd, const std::string& session_id,
                  const std::string& additional_info);
// for HAL
// implemet:
//   SendStart
//   SendCmd except start
bool SendStartCmd(SharedFD fd, const std::string& session_id,
                  const std::string& prompt_text,
                  const std::vector<std::uint8_t>& extra_data,
                  const std::string& locale,
                  const std::vector<teeui::UIOption>& ui_opts);

template <typename... Args>
bool Send(SharedFD fd, const ConfUiCmd cmd, const std::string& session_id,
          Args&&... args) {
  return packet::WritePayload(fd, session_id, ToString(cmd), session_id,
                              std::forward<Args>(args)...);
}

}  // end of namespace confui
}  // end of namespace cuttlefish
