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

#include <atomic>
#include <cstdint>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include <android-base/logging.h>
#include <teeui/utils.h>

#include "common/libs/confui/confui.h"
#include "common/libs/fs/shared_fd.h"
#include "host/commands/kernel_log_monitor/utils.h"
#include "host/libs/config/logging.h"
#include "host/libs/confui/host_mode_ctrl.h"
#include "host/libs/confui/host_renderer.h"
#include "host/libs/confui/host_virtual_input.h"
#include "host/libs/screen_connector/screen_connector.h"

namespace cuttlefish {
namespace confui {
enum class MainLoopState : std::uint32_t {
  kInit = 1,
  kInSession = 2,
  kWaitstop = 3,  // wait ack after sending confirm/cancel
  kSuspended = 4,
  kInvalid = 5
};

enum class UserResponse : std::uint32_t {
  kConfirm = 1,
  kCancel = 2,
  kDisconnect = 3,
  kUnknown = 4
};

class HostServer : public HostVirtualInput {
 public:
  static std::shared_ptr<HostServer> Get(
      std::shared_ptr<HostModeCtrl> host_mode_ctrl,
      std::shared_ptr<cuttlefish::ScreenConnectorFrameRenderer>
          screen_connector);

  void Start();  // start this server itself
  virtual ~HostServer();

  // implement input interfaces
  virtual void PressConfirmButton(const bool is_down) override;
  virtual void PressCancelButton(const bool is_down) override;
  virtual bool IsConfUiActive() override;

 private:
  explicit HostServer(std::shared_ptr<cuttlefish::HostModeCtrl> host_mode_ctrl,
                      std::shared_ptr<cuttlefish::ScreenConnectorFrameRenderer>
                          screen_connector);
  HostServer() = delete;

  /**
   * basic prompt flow:
   * (1) Without preemption
   *  send "kStart" with confirmation message
   *  wait kCliAck from the host service with the echoed command
   *  wait the confirmation/cancellation (or perhaps reset?)
   *  send kStop
   *  wait kCliAck from the host service with the echoed command
   *
   * (2) With preemption (e.g.)
   *  send "kStart" with confirmation message
   *  wait kCliAck from the host service with the echoed command
   *  wait the confirmation/cancellation (or perhaps reset?)
   *  send kSuspend  // when HAL is preempted
   *  send kRestore  // when HAL resumes
   *  send kStop
   *
   *  From the host end, it is a close-to-Mealy FSM.
   *  There are four states S = {init, session, wait_ack, suspended}
   *
   *  'session' means in a confirmation session. 'wait_ack' means
   *  server sends the confirmation and waiting "stop" command from HAL
   *  'suspended' means the HAL service is preemptied. So, the host
   *  should render the Android guest frames but keep the confirmation
   *  UI session and frame
   *
   *  The inputs are I = {u, g}. 'u' is the user input from vnc/webRTC
   *  clients. Note that the host service serialized the concurrent user
   *  inputs from multiple clients. 'g' is the command from the HAL service
   *
   *  The transition rules:
   *    (S, I) --> (S, O) where O is the output
   *
   *   init, g(start) -->  session, set Conf UI mode, render a frame
   *   session, u(cancel/confirm) --> waitstop, send the result to HAL
   *   session, g(suspend) --> suspend, create a saved session
   *   session, g(abort)   --> init, clear saved frame
   *   waitstop, g(stop) --> init, clear saved frame
   *   waitstop, g(suspend) --> suspend, no need to save the session
   *   waitstop, g(abort) --> init, clear saved frame
   *   suspend, g(restore) --> return to the saved state, restore if there's a
   *                           saved session
   *   suspend, g(abort) --> init, clear saved frame
   *
   * For now, we did not yet implement suspend or abort.
   */
  [[noreturn]] void MainLoop();

  // create a frame, and render it
  bool RenderDialog(const std::string& msg, const std::string& locale = "en");

  // re-render the existing frame if any
  void ReRenderFrame();

  MainLoopState HandleInit(const bool is_user_input, SharedFD mock_cli,
                           const packet::Payload& header,
                           const std::string& payload_in_string);

  MainLoopState HandleWaitstop(const bool is_user_input, SharedFD mock_cli,
                               const packet::Payload& header);

  MainLoopState HandleInSession(const bool is_user_input, SharedFD mock_cli,
                                const packet::Payload& header);

  void IntoInitState() {
    // common action done when the state is back to init state
    is_frame_saved_ = false;  // stop others from rendering the Conf UI frame
    saved_frame_ = nullptr;
    host_mode_ctrl_->SetMode(HostModeCtrl::ModeType::kAndroidMode);
  }
  SharedFD EstablishHalConnection(SharedFDSet& read_set);

  // failed to start dialog, etc
  // basically, will reset the session, so start from the beginning in the same
  // sessionxb
  void ResetOnCommandFailure();

  // private error message on file I/O error
  bool ErrorOnRead(const int n, const bool is_fatal);
  bool ErrorOnWrite(const int n, const bool is_fatal);

  const std::uint32_t display_num_;
  std::shared_ptr<HostModeCtrl> host_mode_ctrl_;
  std::shared_ptr<ScreenConnectorFrameRenderer> screen_connector_;

  // this member creates a raw frame
  ConfUiRenderer renderer_;

  std::string input_socket_path_;
  std::string mock_socket_path_;

  /*
   * There are N vnc/webrtc clients, and 1 device.
   *
   * All N cliens share one confui_host_server as the virtual input
   * i.e. The server implements "confui_virtual_input" interfaces
   *
   * For reasons, the input from each client as well as the guest HAL
   * should create an event for the server to wake up by Select.
   *
   * Thus, effectively, N clients shares one socket, and when they call,
   * for example, PressCancelButton, it gets a mutex, send a packet to
   * the shared socket. The other end of the shared socket is the
   * host_user_input_serv_socket_. This is watched by the main loop
   */
  SharedFD host_user_input_serv_socket_;
  SharedFD host_user_input_cli_socket_;
  SharedFD mock_guest_hal_socket_;
  std::mutex input_socket_mtx_;

  // to call RenderConfirmationUi()
  std::atomic<MainLoopState> state_;
  std::atomic<MainLoopState> saved_state_;  // for restore/suspend
  std::atomic<bool> is_frame_saved_;
  std::shared_ptr<std::vector<std::uint32_t>> saved_frame_;

  std::thread main_loop_thread_;
  std::thread timed_renderer_thread_;
};

}  // end of namespace confui
}  // end of namespace cuttlefish
