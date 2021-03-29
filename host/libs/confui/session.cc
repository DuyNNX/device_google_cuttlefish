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

#include "host/libs/confui/session.h"

namespace cuttlefish {
namespace confui {

Session::Session(const std::string& session_id, const std::uint32_t display_num,
                 ConfUiRenderer& host_renderer,
                 std::shared_ptr<HostModeCtrl> host_mode_ctrl,
                 std::shared_ptr<ScreenConnectorFrameRenderer> screen_connector)
    : session_id_{session_id},
      display_num_{display_num},
      renderer_{host_renderer},
      host_mode_ctrl_{host_mode_ctrl},
      screen_connector_{screen_connector},
      state_{MainLoopState::kInit},
      saved_state_{MainLoopState::kInit},
      is_to_delete_{false} {}

bool Session::IsConfUiActive() const {
  if (state_ == MainLoopState::kInSession ||
      state_ == MainLoopState::kWaitstop) {
    return true;
  }
  return false;
}

std::shared_ptr<TeeUiFrame> Session::RenderTeeFrame(const std::string& msg,
                                                    const std::string& locale) {
  std::shared_ptr<TeeUiFrame> teeui_frame =
      renderer_.RenderRawFrame(msg, locale);
  DEBUG_("RenderDialog is called by ", thread::GetName());

  if (!teeui_frame) {
    ERROR_("Raw frame rendering failed");
    return teeui_frame;
  }
  // save the unprocessed pixel frame
  prompt_ = msg;
  locale_ = locale;

  return teeui_frame;
}

bool Session::RenderDialog(const std::string& msg, const std::string& locale) {
  std::shared_ptr<TeeUiFrame> teeui_frame = RenderTeeFrame(msg, locale);
  if (!teeui_frame) {
    return false;
  }

  DEBUG_("actually trying to render the frame ", thread::GetName());
  auto raw_frame = reinterpret_cast<std::uint8_t*>(teeui_frame->data());
  return screen_connector_->RenderConfirmationUi(display_num_, raw_frame);
}

bool Session::IsInActive() const {
  return (state_ == MainLoopState::kInit ||
          state_ == MainLoopState::kSuspended);
}

bool Session::IsToDeleted() const {
  if (!is_to_delete_) {
    return false;
  }
  if (state_ != MainLoopState::kInit) {
    FATAL_("When the session is to be deleted, don't forget to make it kInit");
  }
  return true;
}

MainLoopState Session::Transition(const bool is_user_input, SharedFD& mock_cli,
                                  const FsmInput fsm_input,
                                  const std::string& payload) {
  switch (state_) {
    case MainLoopState::kInit: {
      HandleInit(is_user_input, mock_cli, fsm_input, payload);
    } break;
    case MainLoopState::kInSession: {
      HandleInSession(is_user_input, mock_cli, fsm_input);
    } break;
    case MainLoopState::kWaitstop: {
      if (is_user_input) {
        DEBUG_("User input ignored ", ToString(fsm_input), " : ", payload,
               " at state ", ToString(state_));
      }
      HandleWaitstop(is_user_input, mock_cli, fsm_input);
    } break;
    default:
      // host service explicitly calls restore and suspend
      FATAL_("Must not be in the state of ", ToString(state_));
      break;
  }
  return state_;
};

bool Session::Suspend(SharedFD mock_cli) {
  if (state_ == MainLoopState::kInit) {
    // HAL sent wrong command
    FATAL_("HAL sent wrong command, suspend, when the session is in kIinit");
    return false;
  }
  if (state_ == MainLoopState::kSuspended) {
    DEBUG_("Already kSuspended state");
    return false;
  }
  saved_state_ = state_;
  state_ = MainLoopState::kSuspended;
  host_mode_ctrl_->SetMode(HostModeCtrl::ModeType::kAndroidMode);
  packet::SendAck(
      mock_cli, [](const int n) -> bool { return ErrorOnWrite(n, true); },
      session_id_, /* is success */ true, "suspended");
  return true;
}

bool Session::Restore(SharedFD mock_cli) {
  if (state_ == MainLoopState::kInit) {
    // HAL sent wrong command
    FATAL_("HAL sent wrong command, restore, when the session is in kIinit");
    return false;
  }

  if (state_ != MainLoopState::kSuspended) {
    DEBUG_("Already Restored to state " + ToString(state_));
    return false;
  }
  host_mode_ctrl_->SetMode(HostModeCtrl::ModeType::kConfUI_Mode);
  if (!RenderDialog(prompt_ + " Restored", locale_)) {
    // the confirmation UI is driven by a user app, not running from the start
    // automatically so that means webRTC/vnc should have been set up
    ERROR_(
        "Dialog is not rendered. However, it should. No webRTC can't initiate "
        "any confirmation UI.");
    packet::SendAck(
        mock_cli, [](const int n) -> bool { return ErrorOnWrite(n, true); },
        session_id_, false, "render failed in restore");
    state_ = MainLoopState::kInit;
    return false;
  }
  packet::SendAck(
      mock_cli, [](const int n) -> bool { return ErrorOnWrite(n, true); },
      session_id_, true, "restored");
  state_ = saved_state_;
  saved_state_ = MainLoopState::kInit;
  return true;
}

void Session::HandleInit(const bool is_user_input, SharedFD mock_cli,
                         const FsmInput fsm_input,
                         const std::string& payload_in_string) {
  using namespace cuttlefish::confui::packet;

  if (is_user_input) {
    // ignore user input
    state_ = MainLoopState::kInit;
    return;
  }
  MainLoopState next_state = MainLoopState::kInit;
  DEBUG_(ToString(fsm_input), " is handled in HandleInit");
  switch (fsm_input) {
    case FsmInput::kHalStart:
      next_state = MainLoopState::kInSession;
      break;
    case FsmInput::kHalStop:
    case FsmInput::kHalAbort:
      next_state = MainLoopState::kInit;
      ERROR_(ToString(fsm_input),
             " is not meaningful, and the state will stay as kInit");
      break;
    default:
      FATAL_("invalid cmd for Init State: ", ToString(fsm_input));
      state_ = MainLoopState::kInit;
      return;
  }

  // Start Session
  DEBUG_("Sending ack to mock_cli: ", Enum2Base(ConfUiCmd::kCliAck));
  host_mode_ctrl_->SetMode(HostModeCtrl::ModeType::kConfUI_Mode);
  auto confirmation_msg = payload_in_string;
  if (!RenderDialog(confirmation_msg, "en")) {
    // the confirmation UI is driven by a user app, not running from the start
    // automatically so that means webRTC/vnc should have been set up
    ERROR_(
        "Dialog is not rendered. However, it should. No webRTC can't initiate "
        "any confirmation UI.");
    SendIoError(mock_cli);
    state_ = MainLoopState::kInit;
    return;
  }
  packet::SendAck(
      mock_cli, [](const int n) -> bool { return ErrorOnWrite(n, true); },
      session_id_, true, "started");
  state_ = next_state;
  return;
}

void Session::HandleInSession(const bool is_user_input, SharedFD mock_cli,
                              const FsmInput fsm_input) {
  if (is_user_input) {
    // send to mock_cli either confirm or cancel
    if (fsm_input != FsmInput::kUserConfirm &&
        fsm_input != FsmInput::kUserCancel) {
      /*
       * For now, for debugging purpose, this will kill the process.
       * When valid inpus are extended, this here must change
       *
       */
      packet::SendAck(
          mock_cli, [](const int n) -> bool { return ErrorOnWrite(n, true); },
          session_id_, true, "invalid user input error");
      FATAL_("Input must be either confirm or cancel for now.");
      // control not reaching here
      return;
    }

    DEBUG_("In HandlieInSession, session ", session_id_,
           " is sending the user input ", ToString(fsm_input));
    auto selection = UserResponse::kConfirm;
    if (fsm_input == FsmInput::kUserCancel) {
      selection = UserResponse::kCancel;
    }
    packet::SendResponse(
        mock_cli, [](const int n) -> bool { return ErrorOnWrite(n, true); },
        session_id_, selection);
    state_ = MainLoopState::kWaitstop;
    return;
  }

  if (fsm_input == FsmInput::kHalAbort) {
    DEBUG_("Handling Abort in InSession.");
    IntoInitState();
    packet::SendAck(
        mock_cli, [](const int n) -> bool { return ErrorOnWrite(n, true); },
        session_id_, true, "aborted");
    DEBUG_("Sent abort message, aborted, in InSession.");
    state_ = MainLoopState::kInit;
    return;
  }

  FATAL_("HandleInSession with stop, suspend, etc, not supported today.");
  state_ = MainLoopState::kInvalid;
  return;
}

void Session::HandleWaitstop(const bool is_user_input, SharedFD mock_cli,
                             const FsmInput fsm_input) {
  using namespace cuttlefish::confui::packet;

  if (is_user_input) {
    // ignore user input
    state_ = MainLoopState::kWaitstop;
    return;
  }

  if (fsm_input == FsmInput::kHalStop || fsm_input == FsmInput::kHalAbort) {
    IntoInitState();
    std::string respond_msg = "aborted";
    if (fsm_input == FsmInput::kHalStop) {
      respond_msg = "stopped";
    }
    DEBUG_("Handling Abort in Waitstop.");
    packet::SendAck(
        mock_cli, [](const int n) -> bool { return ErrorOnWrite(n, true); },
        session_id_, true, respond_msg);
    DEBUG_("Handling Abort in Waitstop. Sent Ack with message: ", respond_msg);
    state_ = MainLoopState::kInit;
    return;
  }
  FATAL_("In Waitstop, received wrong HAL command ", ToString(fsm_input));
  state_ = MainLoopState::kInvalid;
  return;
}

}  // end of namespace confui
}  // end of namespace cuttlefish
