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

#include "common/libs/confui/protocol.h"

#include <map>
#include <sstream>
#include <unordered_map>
#include <vector>

#include <android-base/strings.h>

#include "common/libs/confui/packet.h"
#include "common/libs/confui/utils.h"
#include "common/libs/fs/shared_buf.h"

namespace cuttlefish {
namespace confui {
template <typename... Args>
static bool Send(SharedFD fd, const ConfUiCmd cmd,
                 const std::string& session_id, Args&&... args) {
  return packet::WritePayload(fd, session_id, ToString(cmd), session_id,
                              std::forward<Args>(args)...);
}

std::string ToDebugString(const ConfUiCmd& cmd, const bool is_debug) {
  std::stringstream ss;
  ss << "of " << Enum2Base(cmd);
  std::string suffix = "";
  if (is_debug) {
    suffix.append(ss.str());
  }
  static std::unordered_map<ConfUiCmd, std::string> look_up_tab{
      {ConfUiCmd::kUnknown, "kUnknown"},
      {ConfUiCmd::kStart, "kStart"},
      {ConfUiCmd::kStop, "kStop"},
      {ConfUiCmd::kCliAck, "kCliAck"},
      {ConfUiCmd::kCliRespond, "kCliRespond"},
      {ConfUiCmd::kAbort, "kAbort"},
      {ConfUiCmd::kSuspend, "kSuspend"},
      {ConfUiCmd::kRestore, "kRestore"},
      {ConfUiCmd::kUserInputEvent, "kUserInputEvent"}};
  if (look_up_tab.find(cmd) != look_up_tab.end()) {
    return look_up_tab[cmd] + suffix;
  }
  return "kUnknown" + suffix;
}

std::string ToString(const ConfUiCmd& cmd) { return ToDebugString(cmd, false); }
std::string ToString(const ConfUiMessage& msg) {
  std::stringstream ss;
  ss << "[" << msg.session_id_ << "," << msg.type_ << ", ";
  for (auto const& token : msg.msg_) {
    std::string s{token.cbegin(), token.cend()};
    ss << s << ", ";
  }
  std::string result = ss.str();
  if (msg.msg_.size() > 0) {
    result.pop_back();
    result.pop_back();
  }
  result.append("]");
  return result;
}

ConfUiCmd ToCmd(std::uint32_t i) {
  std::vector<ConfUiCmd> all_cmds{
      ConfUiCmd::kStart,      ConfUiCmd::kStop,           ConfUiCmd::kCliAck,
      ConfUiCmd::kCliRespond, ConfUiCmd::kAbort,          ConfUiCmd::kSuspend,
      ConfUiCmd::kRestore,    ConfUiCmd::kUserInputEvent, ConfUiCmd::kUnknown};

  for (auto& cmd : all_cmds) {
    if (i == Enum2Base(cmd)) {
      return cmd;
    }
  }
  return ConfUiCmd::kUnknown;
}

ConfUiCmd ToCmd(const std::string& cmd_str) {
  static std::map<std::string, ConfUiCmd> cmds = {
      {"kStart", ConfUiCmd::kStart},
      {"kStop", ConfUiCmd::kStop},
      {"kCliAck", ConfUiCmd::kCliAck},
      {"kCliRespond", ConfUiCmd::kCliRespond},
      {"kAbort", ConfUiCmd::kAbort},
      {"kSuspend", ConfUiCmd::kSuspend},
      {"kRestore", ConfUiCmd::kRestore},
      {"kUserInputEvent", ConfUiCmd::kUserInputEvent},
  };
  if (cmds.find(cmd_str) != cmds.end()) {
    return cmds[cmd_str];
  }
  return ConfUiCmd::kUnknown;
}

std::string ToString(const teeui::UIOption ui_opt) {
  if (ui_opt == teeui::UIOption::AccessibilityInverted) {
    return "accessibility_inverted";
  }
  if (ui_opt == teeui::UIOption::AccessibilityMagnified) {
    return "accessibility_magnified";
  }
  ConfUiLog(ERROR) << "The given UI option is not recognized by ConfUI library."
                   << " Update the library accordingly.";
  return "";
}

std::optional<teeui::UIOption> ToUiOption(const std::string& src) {
  if (src == "accessibility_inverted") {
    return {teeui::UIOption::AccessibilityInverted};
  }
  if (src == "accessibility_magnified") {
    return {teeui::UIOption::AccessibilityMagnified};
  }
  return std::nullopt;
}

std::string ToCliAckMessage(const bool is_success, const std::string& message) {
  std::string header = "error:";
  if (is_success) {
    header = "success:";
  }
  return header + message;
}

std::string ToCliAckSuccessMsg(const std::string& message) {
  return ToCliAckMessage(true, message);
}

std::string ToCliAckErrorMsg(const std::string& message) {
  return ToCliAckMessage(false, message);
}

std::optional<ConfUiMessage> RecvConfUiMsg(const std::string& session_id,
                                           SharedFD fd) {
  if (!fd->IsOpen()) {
    ConfUiLog(ERROR) << "file, socket, etc, is not open to read";
    return std::nullopt;
  }

  auto confui_packet_opt = packet::ReadPayload(fd);
  if (!confui_packet_opt) {
    return std::nullopt;
  }

  auto confui_packet = confui_packet_opt.value();
  auto recv_session_id = confui_packet.session_id_;
  if (session_id != recv_session_id) {
    ConfUiLog(ERROR) << "Received Session ID (" << recv_session_id
                     << ") is not the expected one (" << session_id << ")";
    return std::nullopt;
  }
  return {{confui_packet.session_id_, confui_packet.type_,
           confui_packet.additional_info_}};
}

std::optional<ConfUiAckMessage> IntoCliAckCmd(const ConfUiMessage& message) {
  auto type = message.type_;
  auto& contents = message.msg_;
  if (ToCmd(type) != ConfUiCmd::kCliAck) {
    ConfUiLog(ERROR) << "Received cmd is not ack but " << type;
    return std::nullopt;
  }

  if (contents.size() != 2) {
    ConfUiLog(ERROR)
        << "Ack message should only have pass/fail and a status message";
    return std::nullopt;
  }

  const std::string success_str(contents[0].begin(), contents[0].end());
  const bool is_success = (success_str == "success");
  const std::string status_message(contents[1].begin(), contents[1].end());
  ConfUiAckMessage ack_msg{message.session_id_, is_success, status_message};
  return {ack_msg};
}

std::optional<ConfUiStartMessage> IntoStartCmd(const ConfUiMessage& message) {
  if (message.msg_.size() < 4) {
    ConfUiLog(ERROR) << "ConfUiMessage for kStart is ill-formatted: "
                     << ToString(message);
    return std::nullopt;
  }
  std::vector<teeui::UIOption> ui_opts;
  for (auto itr = message.msg_.begin() + 3; itr != message.msg_.end(); itr++) {
    std::string opt_str{itr->begin(), itr->end()};
    auto ui_opt_optional = ToUiOption(opt_str);
    if (!ui_opt_optional) {
      ConfUiLog(ERROR) << "Wrong UiOption String : " << opt_str;
      return std::nullopt;
    }
    ui_opts.emplace_back(ui_opt_optional.value());
  }
  ConfUiStartMessage sm{
      message.session_id_,
      std::string(message.msg_[0].begin(), message.msg_[0].end()),
      message.msg_[1],
      std::string(message.msg_[2].begin(), message.msg_[2].end()), ui_opts};
  return {sm};
}

bool SendAck(SharedFD fd, const std::string& session_id, const bool is_success,
             const std::string& status_message) {
  std::string success_fail_str = is_success ? "success" : "fail";
  return Send(fd, ConfUiCmd::kCliAck, session_id, success_fail_str,
              status_message);
}

bool SendResponse(SharedFD fd, const std::string& session_id,
                  const std::string& additional_info) {
  return Send(fd, ConfUiCmd::kCliRespond, session_id, additional_info);
}

}  // end of namespace confui
}  // end of namespace cuttlefish
