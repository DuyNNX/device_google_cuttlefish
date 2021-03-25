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

using cuttlefish::confui::packet::Payload;
using cuttlefish::confui::packet::ReadPayload;
using cuttlefish::confui::packet::WritePayload2;

namespace cuttlefish {
namespace confui {
static std::string ToString(const MainLoopState& state) {
  switch (state) {
    case MainLoopState::kInit:
      return "kInit";
    case MainLoopState::kInSession:
      return "kInSession";
    case MainLoopState::kWaitstop:
      return "kWaitstop";
    case MainLoopState::kSuspended:
      return "kSuspended";
    default:
      return "kInvalid";
  }
}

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
          mock_socket_path_, false, SOCK_STREAM, 0666)),
      state_{MainLoopState::kInit},
      saved_state_{MainLoopState::kInit},
      is_frame_saved_{false} {}

void HostServer::Start() {
  auto main = [this]() { this->MainLoop(); };
  main_loop_thread_ = thread::RunThread("MainLoop", main);
  host_user_input_cli_socket_ = cuttlefish::SharedFD::SocketLocalClient(
      input_socket_path_, false, SOCK_STREAM, 0666);
  DEBUG_("configured internal socket based input.");
  return;
}

void HostServer::PressConfirmButton(const bool is_down) {
  is_confirm_up = !is_down;
  if (state_ != MainLoopState::kInSession || is_down) {
    // ignore
    return;
  }
  // shared by N vnc/webRTC clients
  std::lock_guard<std::mutex> lock(input_socket_mtx_);
  auto confirm = cuttlefish::confui::UserResponse::kConfirm;
  WritePayload2(
      host_user_input_cli_socket_,
      [](const int n) -> bool {
        ERROR_("confirm write error.");
        (void)n;
        return false;
      },
      static_cast<std::uint32_t>(confirm), true);
}

void HostServer::PressCancelButton(const bool is_down) {
  is_cancel_up = !is_down;
  if (state_ != MainLoopState::kInSession || is_down) {
    // ignore
    return;
  }
  // shared by N vnc/webRTC clients
  std::lock_guard<std::mutex> lock(input_socket_mtx_);
  auto cancel = cuttlefish::confui::UserResponse::kCancel;
  WritePayload2(
      host_user_input_cli_socket_,
      [](const int n) {
        ERROR_("cancel write error.");
        (void)n;
        return false;
      },
      static_cast<std::uint32_t>(cancel), true);
}

bool HostServer::IsConfUiActive() {
  if (state_ == MainLoopState::kInSession ||
      state_ == MainLoopState::kWaitstop) {
    return true;
  }
  return false;
}

bool HostServer::ErrorOnRead(const int n_read, const bool fatal) {
  if (fatal) {
    FATAL_("Error occurs on Read");
  }
  ERROR_("Error occurs on Read. Read ", n_read, " bytes");
  return false;
}

bool HostServer::ErrorOnWrite(const int n_write, const bool fatal) {
  if (fatal) {
    FATAL_("Error occurs on Write");
  }
  ERROR_("Error occurs on Write. Wrote ", n_write, " bytes");
  return false;
}

SharedFD HostServer::EstablishHalConnection(SharedFDSet& read_set) {
  DEBUG_("mock hal socket = ", mock_guest_hal_socket_->GetFd());
  DEBUG_("mock host input socket = ", host_user_input_serv_socket_->GetFd());

  // discard all pending inputs whatsoever
  for (auto itr = read_set.begin(); itr != read_set.end(); itr++) {
    if (*itr != mock_guest_hal_socket_) {
      DEBUG_("before mock, discarding..", (*itr)->GetFd());
      // take input for the Finite States Machine below
      ReadPayload(*itr,
                  [this](const int n) -> bool { return ErrorOnRead(n, true); });
    }
  }
  DEBUG_("Waiting mock accepting");
  auto new_cli = SharedFD::Accept(*mock_guest_hal_socket_);
  DEBUG_("mock client accepted on FD: ", new_cli->GetFd());
  return new_cli;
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
  state_ = MainLoopState::kInit;

  SharedFDSet read_set;
  read_set.Set(mock_guest_hal_socket_);
  MainLoopState prev_state = MainLoopState::kInvalid;
  while (true) {
    // read input for FSM
    read_set.Zero();
    read_set.Set(mock_guest_hal_socket_);
    for (auto fd : clients) {
      read_set.Set(fd);
    }

    int num_fds = Select(&read_set, nullptr, nullptr, nullptr);
    CHECK(num_fds > 0) << "Confui: Select Error: " << num_fds << " is returned";

    DEBUG_("check if mock server socket is set");
    if (read_set.IsSet(mock_guest_hal_socket_)) {
      DEBUG_("mock server socket is set");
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
      auto opted_msg = ReadPayload(
          *itr, [this](const int n) -> bool { return ErrorOnRead(n, true); });
      if (!opted_msg) {
        FATAL_("opted_msg nullopt");
      }
      auto& [header, payload] = opted_msg.value();

      const bool is_user_input = (*itr != mock_cli);
      std::string src = is_user_input ? "input" : "mock";
      DEBUG_(src, " sent ", static_cast<std::uint32_t>(header.cmd_), " : ",
             payload, " at state ", ToString(state_));

      // Calculate state transition & output per the input
      DEBUG_("Current state is ", ToString(state_));

      switch (state_) {
        case MainLoopState::kInit: {
          state_ = HandleInit(is_user_input, mock_cli, header, payload);
        } break;
        case MainLoopState::kInSession: {
          if (is_user_input) {
            DEBUG_("User input ignored ",
                   static_cast<std::uint32_t>(header.cmd_), " : ", payload,
                   " at state ", ToString(state_));
          }
          state_ = HandleInSession(is_user_input, mock_cli, header);
        } break;
        case MainLoopState::kWaitstop: {
          if (is_user_input) {
            DEBUG_("User input ignored ",
                   static_cast<std::uint32_t>(header.cmd_), " : ", payload,
                   " at state ", ToString(state_));
          }
          state_ = HandleWaitstop(is_user_input, mock_cli, header);
        } break;
        case MainLoopState::kSuspended: {
          if (*itr != mock_cli) {
            // ignore
          }
          FATAL_("not here today");
        } break;
        default:
          FATAL_("Must not be in the state of ", ToString(state_));
          break;
      }
      DEBUG_("the state transitioned to  ", ToString(state_), " from ",
             ToString(prev_state));
      prev_state = state_;
    }
  }
}

/**
 * be careful! this doesn't check the HostModeCtrl
 *
 */
void HostServer::ReRenderFrame() {
  if (!is_frame_saved_) {
    return;
  }

  if (!screen_connector_->IsCallbackSet()) {
    DEBUG_("callback is not set yet seen by ", thread::GetName());
    // screen connector isn't set.
    // the device is still in confirmation UI session
    // only that the user won't see it on the client screen
    //
    // this is like the user never push double-click power button
    // on a physical device
    return;
  }
  DEBUG_("actually rendering the frame ", thread::GetName());
  auto raw_frame = reinterpret_cast<std::uint8_t*>(saved_frame_->data());
  screen_connector_->RenderConfirmationUi(display_num_, raw_frame);
}

bool HostServer::RenderDialog(const std::string& msg,
                              const std::string& locale) {
  auto raw_frame = renderer_.RenderRawFrame(msg, locale);
  DEBUG_("RenderDialog is called by ", thread::GetName());

  if (!raw_frame) {
    ERROR_("Raw frame rendering failed");
    return false;
  }
  // get the unprocessed pixel frame
  saved_frame_ = raw_frame;
  DEBUG_("checking the size of saved_frame_ ",
         (saved_frame_ ? saved_frame_->size() : 0));
  is_frame_saved_ = true;

  ReRenderFrame();
  return true;
}

MainLoopState HostServer::HandleInit(const bool is_user_input,
                                     SharedFD mock_cli, const Payload& header,
                                     const std::string& payload_in_string) {
  using namespace cuttlefish::confui::packet;
  is_frame_saved_ = false;  // invalidating the frame if ever saved
  if (is_user_input) {
    // ignore user input
    return MainLoopState::kInit;
  }

  MainLoopState next_state = MainLoopState::kInit;
  const auto cmd = static_cast<std::uint32_t>(header.cmd_);
  DEBUG_(cmd, " is handled in HandleInit");
  switch (cmd) {
    case Enum2Base(ConfUiCmd::kStart):
      next_state = MainLoopState::kInSession;
      break;
    case Enum2Base(ConfUiCmd::kStop):
    case Enum2Base(ConfUiCmd::kAbort):
      next_state = MainLoopState::kInit;
      ERROR_(cmd, " is not meaningful, and the state will stay as kInit");
      break;
    case Enum2Base(ConfUiCmd::kSuspend):
      FATAL_("Suspend is not implemente in kInit");
      next_state = MainLoopState::kInit;
      break;
    case Enum2Base(ConfUiCmd::kRestore):
      FATAL_(cmd, " is  not yet implemented");
      next_state = MainLoopState::kInvalid;  // no saved session to restore
      break;
    default:
      FATAL_("invalid cmd for Init State: ", cmd);
      return MainLoopState::kInit;
      break;
  }

  // Start Session
  DEBUG_("Sending ack to mock_cli: ",
         static_cast<std::uint32_t>(ConfUiCmd::kCliAck));
  host_mode_ctrl_->SetMode(HostModeCtrl::ModeType::kConfUI_Mode);
  auto confirmation_msg = payload_in_string;
  if (!RenderDialog(confirmation_msg, "en")) {
    // TODO: ResetOnCommandFailure();
    FATAL_("not implemented");
    return MainLoopState::kInit;
  }
  WritePayload2(
      mock_cli, [this](const int n) -> bool { return ErrorOnWrite(n, true); },
      static_cast<std::uint32_t>(ConfUiCmd::kCliAck), true,
      ToCliAckSuccessMsg("started"));
  return next_state;
}

MainLoopState HostServer::HandleInSession(const bool is_user_input,
                                          SharedFD mock_cli,
                                          const Payload& header) {
  if (is_user_input) {
    // send to mock_cli either confirm or cancel
    const auto input_cancel_cmd =
        static_cast<std::uint32_t>(UserResponse::kCancel);
    const auto input_confirm_cmd =
        static_cast<std::uint32_t>(UserResponse::kConfirm);

    if (header.cmd_ != input_confirm_cmd && header.cmd_ != input_cancel_cmd) {
      WritePayload2(
          mock_cli,
          [this](const int n) -> bool { return ErrorOnWrite(n, true); },
          static_cast<std::uint32_t>(ConfUiCmd::kCliAck), true,
          ToCliAckErrorMsg("Invalid user input error"));
      FATAL_("Input must be either confirm or cancel for now.");
      // control not reaching here
    }
    std::string payload =
        (header.cmd_ == input_cancel_cmd) ? "cancel" : "confirm";

    WritePayload2(
        mock_cli, [this](const int n) -> bool { return ErrorOnWrite(n, true); },
        static_cast<std::uint32_t>(ConfUiCmd::kCliRespond), true, payload);
    return MainLoopState::kWaitstop;
  }

  const auto cmd = static_cast<std::uint32_t>(header.cmd_);
  if (cmd == Enum2Base(ConfUiCmd::kAbort)) {
    DEBUG_("Handling Abort in InSession.");
    IntoInitState();
    WritePayload2(
        mock_cli, [this](const int n) -> bool { return ErrorOnWrite(n, true); },
        static_cast<std::uint32_t>(ConfUiCmd::kCliAck), true,
        ToCliAckSuccessMsg("aborted"));
    DEBUG_("Sent abort message, aborted, in InSession.");
    return MainLoopState::kInit;
  }

  FATAL_("HandleInSession with stop, suspend, etc, not supported today.");
  return MainLoopState::kInvalid;
}

MainLoopState HostServer::HandleWaitstop(const bool is_user_input,
                                         SharedFD mock_cli,
                                         const Payload& header) {
  using namespace cuttlefish::confui::packet;

  if (is_user_input) {
    // ignore user input
    return MainLoopState::kWaitstop;
  }

  const auto cmd = header.cmd_;
  if (cmd == Enum2Base(ConfUiCmd::kStop) ||
      cmd == Enum2Base(ConfUiCmd::kAbort)) {
    IntoInitState();
    std::string respond_msg = "aborted";
    if (cmd == Enum2Base(ConfUiCmd::kStop)) {
      respond_msg = "stopped";
    }
    DEBUG_("Handling Abort in Waitstop.");
    WritePayload2(
        mock_cli, [this](const int n) -> bool { return ErrorOnWrite(n, true); },
        static_cast<std::uint32_t>(ConfUiCmd::kCliAck), true,
        ToCliAckSuccessMsg(respond_msg));
    DEBUG_("Handling Abort in Waitstop. Sent Ack with message: ", respond_msg);
    return MainLoopState::kInit;
  }
  FATAL_("In Waitstop, received wrong HAL command ", header.cmd_);
  return MainLoopState::kInvalid;
}

}  // end of namespace confui
}  // end of namespace cuttlefish
