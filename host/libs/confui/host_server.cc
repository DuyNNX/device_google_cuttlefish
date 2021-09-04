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

#include "host/libs/confui/host_server.h"

#include <chrono>
#include <functional>
#include <optional>
#include <tuple>

#include "common/libs/confui/confui.h"
#include "common/libs/fs/shared_buf.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/confui/host_utils.h"

namespace cuttlefish {
namespace confui {
static auto CuttlefishConfigDefaultInstance() {
  auto config = cuttlefish::CuttlefishConfig::Get();
  CHECK(config) << "Config must not be null";
  return config->ForDefaultInstance();
}

static int HalHostVsockPort() {
  return CuttlefishConfigDefaultInstance().confui_host_vsock_port();
}

HostServer& HostServer::Get(
    HostModeCtrl& host_mode_ctrl,
    cuttlefish::ScreenConnectorFrameRenderer& screen_connector) {
  static HostServer host_server{host_mode_ctrl, screen_connector};
  return host_server;
}

HostServer::HostServer(
    cuttlefish::HostModeCtrl& host_mode_ctrl,
    cuttlefish::ScreenConnectorFrameRenderer& screen_connector)
    : display_num_(0),
      host_mode_ctrl_(host_mode_ctrl),
      screen_connector_{screen_connector},
      renderer_(display_num_),
      hal_vsock_port_(HalHostVsockPort()) {
  const size_t max_elements = 20;
  auto ignore_new =
      [](ThreadSafeQueue<std::unique_ptr<ConfUiMessage>>::QueueImpl*) {
        // no op, so the queue is still full, and the new item will be discarded
        return;
      };
  hal_cmd_q_id_ = input_multiplexer_.RegisterQueue(
      HostServer::Multiplexer::CreateQueue(max_elements, ignore_new));
  user_input_evt_q_id_ = input_multiplexer_.RegisterQueue(
      HostServer::Multiplexer::CreateQueue(max_elements, ignore_new));
}

void HostServer::Start() {
  guest_hal_socket_ =
      cuttlefish::SharedFD::VsockServer(hal_vsock_port_, SOCK_STREAM);
  if (!guest_hal_socket_->IsOpen()) {
    ConfUiLog(FATAL) << "Confirmation UI host service mandates a server socket"
                     << "to which the guest HAL to connect.";
    return;
  }
  auto hal_cmd_fetching = [this]() { this->HalCmdFetcherLoop(); };
  auto main = [this]() { this->MainLoop(); };
  hal_input_fetcher_thread_ =
      thread::RunThread("HalInputLoop", hal_cmd_fetching);
  main_loop_thread_ = thread::RunThread("MainLoop", main);
  ConfUiLog(DEBUG) << "configured internal vsock based input.";
  return;
}

void HostServer::HalCmdFetcherLoop() {
  hal_cli_socket_ = EstablishHalConnection();
  if (!hal_cli_socket_->IsOpen()) {
    ConfUiLog(FATAL)
        << "Confirmation UI host service mandates connection with HAL.";
    return;
  }
  while (true) {
    auto msg = RecvConfUiMsg(hal_cli_socket_);
    if (!msg) {
      ConfUiLog(ERROR) << "Error in RecvConfUiMsg from HAL";
      continue;
    }
    input_multiplexer_.Push(hal_cmd_q_id_, std::move(msg));
  }
}

bool HostServer::SendUserSelection(UserResponse::type selection) {
  if (!curr_session_) {
    ConfUiLog(FATAL) << "Current session must not be null";
    return false;
  }
  if (curr_session_->GetState() != MainLoopState::kInSession) {
    // ignore
    return true;
  }
  std::lock_guard<std::mutex> lock(input_socket_mtx_);
  if (selection != UserResponse::kConfirm &&
      selection != UserResponse::kCancel &&
      selection != UserResponse::kUserAbort) {
    ConfUiLog(FATAL) << selection << " must be either "
                     << UserResponse::kConfirm << " or "
                     << UserResponse::kCancel << " or "
                     << UserResponse::kUserAbort;
    return false;  // not reaching here
  }

  auto input = CreateFromUserSelection(GetCurrentSessionId(), selection);

  input_multiplexer_.Push(user_input_evt_q_id_, std::move(input));
  return true;
}

void HostServer::PressConfirmButton(const bool is_down) {
  if (!is_down) {
    return;
  }
  // shared by N vnc/webRTC clients
  SendUserSelection(UserResponse::kConfirm);
}

void HostServer::PressCancelButton(const bool is_down) {
  if (!is_down) {
    return;
  }
  // shared by N vnc/webRTC clients
  SendUserSelection(UserResponse::kCancel);
}

void HostServer::UserAbortEvent() {
  // shared by N vnc/webRTC clients
  SendUserSelection(UserResponse::kUserAbort);
}

bool HostServer::IsConfUiActive() {
  if (!curr_session_) {
    return false;
  }
  return curr_session_->IsConfUiActive();
}

SharedFD HostServer::EstablishHalConnection() {
  ConfUiLog(DEBUG) << "Waiting hal accepting";
  auto new_cli = SharedFD::Accept(*guest_hal_socket_);
  ConfUiLog(DEBUG) << "hal client accepted";
  return new_cli;
}

std::unique_ptr<Session> HostServer::PickSessionFromWaitingQueue(
    const std::string& session_id) {
  if (session_map_.find(session_id) == session_map_.end()) {
    return nullptr;
  }
  std::unique_ptr<Session> temp = std::move(session_map_[session_id]);
  session_map_.erase(session_id);
  return temp;
}

bool HostServer::ComputeCurrentSession(const std::string& session_id,
                                       const ConfUiCmd cmd) {
  if (!curr_session_) {
    if (cmd == ConfUiCmd::kRestore) {
      curr_session_ = std::move(PickSessionFromWaitingQueue(session_id));
      return true;
    }
    if (cmd == ConfUiCmd::kStart) {
      // create a new Session object
      auto raw_ptr = new Session(session_id, display_num_, renderer_,
                                 host_mode_ctrl_, screen_connector_);
      curr_session_ = std::move(std::unique_ptr<Session>(raw_ptr));
      return true;
    }
    // likely a left-over from previously-terminated sessions
    // especially aborted ones
    ConfUiLog(ERROR) << ToString(cmd) << " to " << session_id
                     << " is likely for an aborted session, ignored.";
    // curr_session_ is nullptr
    return true;
  }
  if (curr_session_->GetId() == session_id) {
    // nothing to do
    return true;
  }
  // when there is an active session and the cmd is different,
  // this should be an error.
  ConfUiLog(ERROR) << ToString(cmd) << " for " << session_id
                   << " is delivered to " << curr_session_->GetId();
  return false;
}

// read the comments in the header file
[[noreturn]] void HostServer::MainLoop() {
  while (true) {
    // this gets one input from either queue:
    // from HAL or from all webrtc/vnc clients
    // if no input, sleep until there is
    auto input_ptr = input_multiplexer_.Pop();
    auto& input = *(input_ptr.get());
    const auto session_id = input.GetSessionId();
    const auto cmd = input.GetType();
    const std::string cmd_str(ToString(cmd));

    // take input for the Finite States Machine below
    const bool is_user_input = (cmd == ConfUiCmd::kUserInputEvent);
    std::string src = is_user_input ? "input" : "hal";

    ConfUiLog(DEBUG) << "In Session " << GetCurrentSessionId() << ", "
                     << "in state " << GetCurrentState() << ", "
                     << "received input from " << src << " cmd =" << cmd_str
                     << " going to session " << session_id;

    FsmInput fsm_input = ToFsmInput(input);
    if (is_user_input && !curr_session_) {
      // discard the input, there's no session to take it yet
      // actually, no confirmation UI screen is available
      ConfUiLog(DEBUG) << "Took user input but no active session is available.";
      continue;
    }

    /**
     * Confirmation UI doesn't allow preemption by
     * another confirmation UI session back to back. When it's preempted,
     * HAL must send "kSuspend"
     *
     */
    // curr_session_ is set inside
    auto is_fatal_error = !(ComputeCurrentSession(session_id, cmd));
    ConfUiLog(DEBUG) << "current session is: "
                     << (curr_session_ ? curr_session_->GetId()
                                       : "null session");
    ConfUiLog(DEBUG) << "The state of current session is: "
                     << (curr_session_ ? ToString(curr_session_->GetState())
                                       : "no state for null session");
    if (is_fatal_error) {
      SendAbortCmd(hal_cli_socket_, session_id);
      if (curr_session_) {
        SendAbortCmd(hal_cli_socket_, curr_session_->GetId());
        curr_session_->Abort();
        curr_session_->CleanUp();
        curr_session_ = nullptr;
      }
    }
    if (!curr_session_) {
      ConfUiLog(VERBOSE) << "ignoring " << ToString(input);
      continue;  // to the infinite while loop
    }

    auto is_user_abort = [](ConfUiMessage& msg) -> bool {
      if (msg.GetType() != ConfUiCmd::kUserInputEvent) {
        return false;
      }
      ConfUiUserSelectionMessage& selection =
          static_cast<ConfUiUserSelectionMessage&>(msg);
      return (selection.GetResponse() ==
              cuttlefish::confui::UserResponse::kUserAbort);
    };

    if (is_user_input) {
      ConfUiLog(VERBOSE) << "it is a user input now.";
      if (is_user_abort(input)) {
        ConfUiLog(VERBOSE) << "it is a user abort input.";
        SendAbortCmd(hal_cli_socket_, curr_session_->GetId());
        curr_session_->Abort();
        curr_session_->CleanUp();
        curr_session_ = nullptr;
        continue;  // go to the infinite while loop
      }
      curr_session_->Transition(is_user_input, hal_cli_socket_, fsm_input,
                                input);
    } else {
      ConfUiLog(VERBOSE) << "Handling " << ToString(cmd);
      switch (cmd) {
        case ConfUiCmd::kSuspend:
          curr_session_->Suspend(hal_cli_socket_);
          break;
        case ConfUiCmd::kRestore:
          curr_session_->Restore(hal_cli_socket_);
          break;
        case ConfUiCmd::kAbort:
          // abort command from the HAL
          curr_session_->Abort();
          break;
        default:
          curr_session_->Transition(is_user_input, hal_cli_socket_, fsm_input,
                                    input);
          break;
      }
    }

    // check the session if it is inactive (e.g. init, suspended)
    // and if it is done (transitioned to init from any other state)
    if (curr_session_->IsSuspended()) {
      session_map_[GetCurrentSessionId()] = std::move(curr_session_);
      curr_session_ = nullptr;
      continue;
    }

    if (curr_session_->GetState() == MainLoopState::kAwaitCleanup) {
      curr_session_->CleanUp();
      curr_session_ = nullptr;
    }
    // otherwise, continue with keeping the curr_session_
  }  // end of the infinite while loop
}

}  // end of namespace confui
}  // end of namespace cuttlefish
