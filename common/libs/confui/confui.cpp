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

#include "common/libs/confui/confui.h"

namespace cuttlefish {
namespace confui {
std::string ToString(const ConfUiCmd& cmd) {
  if (cmd == ConfUiCmd::kUnknown) return "kUnknown of 100";
  if (cmd == ConfUiCmd::kStart) return "kStart of 111";
  if (cmd == ConfUiCmd::kStop) return "kStop of 112";
  if (cmd == ConfUiCmd::kCliAck) return "kCliAck of 113";
  if (cmd == ConfUiCmd::kCliRespond) return "kCliRespond of 114";
  if (cmd == ConfUiCmd::kAbort) return "kAbort of 115";
  if (cmd == ConfUiCmd::kSuspend) return "kSuspend of 116";
  if (cmd == ConfUiCmd::kRestore) return "kRestore of 117";
  return "kUnknown of 100";
}

ConfUiCmd ToCmd(int i) {
  if (i == 100) return ConfUiCmd::kUnknown;
  if (i == 111) return ConfUiCmd::kStart;
  if (i == 112) return ConfUiCmd::kStop;
  if (i == 113) return ConfUiCmd::kCliAck;
  if (i == 114) return ConfUiCmd::kCliRespond;
  if (i == 115) return ConfUiCmd::kAbort;
  if (i == 116) return ConfUiCmd::kSuspend;
  if (i == 117) return ConfUiCmd::kRestore;
  return ConfUiCmd::kUnknown;
}

static std::string ToCliAckMessage(const bool is_success,
                                   const std::string& message) {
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

}  // end of namespace confui
}  // namespace cuttlefish
