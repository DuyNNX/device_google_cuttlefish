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
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/confui/host_utils.h"

namespace cuttlefish {
namespace confui {
static auto CuttlefishConfigDefaultInstance() {
  auto config = cuttlefish::CuttlefishConfig::Get();
  return config->ForDefaultInstance();
}

static std::string MockGuestSocketPath() {
  return CuttlefishConfigDefaultInstance().confui_mock_guest_socket_path();
}

static std::string InputSocketPath() {
  return CuttlefishConfigDefaultInstance().confui_input_socket_path();
}

std::shared_ptr<HostServer> HostServer::Get(
    std::shared_ptr<HostModeCtrl> host_mode_ctrl,
    std::shared_ptr<cuttlefish::ScreenConnectorFrameRenderer>
        screen_connector) {
  auto raw_ptr = new HostServer{host_mode_ctrl, screen_connector};
  return std::shared_ptr<HostServer>{raw_ptr};
}

HostServer::~HostServer() {
  if (mock_guest_hal_socket_->IsOpen()) {
    mock_guest_hal_socket_->Close();
  }
  if (host_user_input_serv_socket_->IsOpen()) {
    host_user_input_serv_socket_->Close();
  }
}

HostServer::HostServer(
    std::shared_ptr<cuttlefish::HostModeCtrl> host_mode_ctrl,
    std::shared_ptr<cuttlefish::ScreenConnectorFrameRenderer> screen_connector)
    : display_num_(0),
      host_mode_ctrl_(host_mode_ctrl),
      screen_connector_{screen_connector},
      renderer_(display_num_),
      input_socket_path_(InputSocketPath()),
      mock_socket_path_(MockGuestSocketPath()),
      host_user_input_serv_socket_(cuttlefish::SharedFD::SocketLocalServer(
          input_socket_path_, false, SOCK_STREAM, 0666)),
      mock_guest_hal_socket_(cuttlefish::SharedFD::SocketLocalServer(
          mock_socket_path_, false, SOCK_STREAM, 0666)) {}

void HostServer::Start() {
  auto main = [this]() { this->MainLoop(); };
  main_loop_thread_ = thread::RunThread("MainLoop", main);
  host_user_input_cli_socket_ = cuttlefish::SharedFD::SocketLocalClient(
      input_socket_path_, false, SOCK_STREAM, 0666);
  DEBUG_("configured internal socket based input.");
  return;
}

bool HostServer::SendUserSelection(UserResponse::type selection) {
  if (selection != UserResponse::kConfirm &&
      selection != UserResponse::kCancel) {
    FATAL_(selection, " must be either ", UserResponse::kConfirm, " or ",
           UserResponse::kCancel);
    return false;  // not reaching here
  }
  return packet::SendResponse(
      host_user_input_cli_socket_,
      [&selection](const int n) -> bool {
        ERROR_(selection, " write error.");
        (void)n;
        return false;
      },
      GetCurrentSessionId(), selection);
}

void HostServer::PressConfirmButton(const bool is_down) {
  is_confirm_up = !is_down;
  if (!curr_session_) {
    FATAL_("Current session must not be null");
  }
  if (curr_session_->GetState() != MainLoopState::kInSession || is_down) {
    // ignore
    return;
  }
  // shared by N vnc/webRTC clients
  std::lock_guard<std::mutex> lock(input_socket_mtx_);
  SendUserSelection(UserResponse::kConfirm);
}

void HostServer::PressCancelButton(const bool is_down) {
  is_cancel_up = !is_down;
  if (!curr_session_) {
    FATAL_("Current session must not be null");
  }
  if (curr_session_->GetState() != MainLoopState::kInSession || is_down) {
    // ignore
    return;
  }
  // shared by N vnc/webRTC clients
  std::lock_guard<std::mutex> lock(input_socket_mtx_);
  SendUserSelection(UserResponse::kCancel);
}

bool HostServer::IsConfUiActive() {
  if (!curr_session_) {
    return false;
  }
  return curr_session_->IsConfUiActive();
}

SharedFD HostServer::EstablishHalConnection(SharedFDSet& read_set) {
  DEBUG_("mock hal socket = ", mock_guest_hal_socket_->GetFd());
  DEBUG_("mock host input socket = ", host_user_input_serv_socket_->GetFd());

  // discard all pending inputs whatsoever
  for (auto itr = read_set.begin(); itr != read_set.end(); itr++) {
    if (*itr != mock_guest_hal_socket_) {
      DEBUG_("before mock, discarding..", (*itr)->GetFd());
      // take input for the Finite States Machine below
      RecvConfUiMsg(*itr,
                    [](const int n) -> bool { return ErrorOnRead(n, true); });
    }
  }
  DEBUG_("Waiting mock accepting");
  auto new_cli = SharedFD::Accept(*mock_guest_hal_socket_);
  DEBUG_("mock client accepted on FD: ", new_cli->GetFd());
  return new_cli;
}
std::shared_ptr<Session> HostServer::ComputeCurrentSession(
    const std::string& session_id) {
  if (curr_session_ && (GetCurrentSessionId() != session_id)) {
    FATAL_(curr_session_->GetId(), " is active and in the ", GetCurrentState(),
           " but HAL sends command to ", session_id);
  }
  auto result = GetSession(session_id);
  if (!result) {
    auto raw_ptr = new Session(session_id, display_num_, renderer_,
                               host_mode_ctrl_, screen_connector_);
    result = std::shared_ptr<Session>(raw_ptr);
    session_map_[session_id] = result;
  }
  return result;
}

// read the comments in the header file
[[noreturn]] void HostServer::MainLoop() {
  // get a socket to the (mock) HAL client
  //  auto mock_cli = SharedFD::Accept(*mock_guest_hal_socket_);
  SharedFD mock_cli;

  // note that if not HAL is connected, the state is always kInit
  // Confirmation UI menu won't be rendered, and thus all inputs if ever
  // will be just ignored. Thus, host input server & client connection
  // can wait until HAL connection is established
  auto host_input_cli = SharedFD::Accept(*host_user_input_serv_socket_);
  DEBUG_("mock host input cli socket = ", host_input_cli->GetFd());

  std::vector<SharedFD> clients;
  clients.emplace_back(host_input_cli);

  SharedFDSet read_set;
  read_set.Set(mock_guest_hal_socket_);

  while (true) {
    // read input for FSM
    read_set.Zero();
    read_set.Set(mock_guest_hal_socket_);
    for (auto fd : clients) {
      read_set.Set(fd);
    }

    int num_fds = Select(&read_set, nullptr, nullptr, nullptr);
    CHECK(num_fds > 0) << "Confui: Select Error: " << num_fds << " is returned";

    if (read_set.IsSet(mock_guest_hal_socket_)) {
      mock_cli = EstablishHalConnection(read_set);
      clients.emplace_back(mock_cli);
      continue;
    }

    // we took N inputs for FSM, so let's serialize them
    // and give FSM one by one.
    // After we consume all inputs in the bunch, we will get another bunch
    // by waiting on Select(). But we have only one FSM across the loop
    // iterations
    for (auto itr = read_set.begin(); itr != read_set.end(); itr++) {
      if (!read_set.IsSet(*itr)) {
        continue;
      }
      // take input for the Finite States Machine below
      auto opted_msg = RecvConfUiMsg(
          *itr, [](const int n) -> bool { return ErrorOnRead(n, true); });
      if (!opted_msg) {
        FATAL_("opted_msg nullopt");
      }
      auto& [session_id, cmd_str, payload] = opted_msg.value();

      const bool is_user_input = (*itr != mock_cli);
      std::string src = is_user_input ? "input" : "mock";

      DEBUG_("In Session ", GetCurrentSessionId(), "m in state ",
             GetCurrentState(), " received input from ", src,
             " cmd = ", cmd_str, " and payload = " + payload,
             " going to session ", session_id);

      FsmInput fsm_input = FsmInput::kHalUnknown;
      if (is_user_input) {
        // this is tricky. confirm or cancel is not cmd_ctr but in payload
        // the cmd_str is for kCliRespond
        fsm_input = ToFsmInput(GetAsUserResponse(opted_msg.value()));
      } else {
        fsm_input = ToFsmInput(ToCmd(cmd_str));
      }

      /**
       * When the input is a user input event (e.g. cancel button), it
       * must be ignored when there's no session active. So, the session
       * won't be created on a user input, and a user input to null session
       * will be discarded.
       *
       * For HAL cmd input, a session is created when the current session
       * is null & the session is not in the look up table. If it is in
       * the look up table, the session was active and now suspended. Get
       * it.
       *
       */
      if (is_user_input && !curr_session_) {
        // discard the input, there's no session to take it yet
        // actually, no confirmation UI screen is available
        DEBUG_("Took user input but no active session is available.");
        continue;
      }

      /**
       * if the curr_session_ is null, create one
       * if the curr_session_ is not null but the session id doesn't match,
       * something is wrong. Confirmation UI doesn't allow preemption by
       * another confirmation UI session back to back. When it's preempted,
       * HAL must send "kSuspend"
       *
       */
      curr_session_ = ComputeCurrentSession(session_id);
      DEBUG_("Host service picked up ",
             (curr_session_ ? curr_session_->GetId() : "null session"));
      DEBUG_(
          "The state of current session is ",
          curr_session_ ? ToString(curr_session_->GetState()) : "null session");

      if (is_user_input) {
        curr_session_->Transition(is_user_input, mock_cli, fsm_input, payload);
      } else {
        ConfUiCmd cmd = ToCmd(cmd_str);
        switch (cmd) {
          case ConfUiCmd::kSuspend:
            curr_session_->Suspend(mock_cli);
            break;
          case ConfUiCmd::kRestore:
            curr_session_->Restore(mock_cli);
            break;
          default:
            curr_session_->Transition(is_user_input, mock_cli, fsm_input,
                                      payload);
            break;
        }
      }

      // check the session if it is inactive (e.g. init, suspended)
      // and if it is done (transitioned to init from any other state)
      // if done, remove it from the map and curr_session_ = nullptr
      // if inactive, curr_session_ = nullptr
      if (curr_session_->IsToDeleted()) {
        DEBUG_(GetCurrentSessionId(), " is set to be deleted.");
        session_map_.erase(GetCurrentSessionId());
      }
      if (curr_session_->IsInActive()) {
        curr_session_ = nullptr;
      }
    }
  }
}

}  // end of namespace confui
}  // end of namespace cuttlefish
