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
#include <vector>

#include "common/libs/confui/confui.h"

namespace cuttlefish {
namespace confui {
enum class MainLoopState : std::uint32_t {
  kInit = 1,
  kInSession = 2,
  kWaitstop = 3,  // wait ack after sending confirm/cancel
  kSuspended = 4,
  kInvalid = 5
};

using TeeUiFrame = std::vector<std::uint32_t>;

// FSM input to Session FSM
enum class FsmInput : std::uint32_t {
  kUserConfirm,
  kUserCancel,
  kUserUnknown,
  kHalStart,
  kHalStop,
  kHalSuspend,
  kHalRestore,
  kHalAbort,
  kHalUnknown
};

std::string ToString(FsmInput input);
std::string ToString(const MainLoopState& state);

FsmInput ToFsmInput(ConfUiCmd hal_cmd);
// cancel or confirm to FsmInput
FsmInput ToFsmInput(UserResponse::type user_response);

inline bool ErrorOnRead(const int n_read, const bool fatal) {
  if (fatal) {
    FATAL_("Error occurs on Read");
  }
  ERROR_("Error occurs on Read. Read ", n_read, " bytes");
  return false;
}

inline bool ErrorOnWrite(const int n_write, const bool fatal) {
  if (fatal) {
    FATAL_("Error occurs on Write");
  }
  ERROR_("Error occurs on Write. Wrote ", n_write, " bytes");
  return false;
}

}  // end of namespace confui
}  // end of namespace cuttlefish
