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

#include "host/commands/confui_test/confui_mock_helper.h"

static auto CuttlefishConfigDefaultInstance() {
  auto config = cuttlefish::CuttlefishConfig::Get();
  return config->ForDefaultInstance();
}

static std::string MockGuestSocketPath() {
  return CuttlefishConfigDefaultInstance().confui_mock_guest_socket_path();
}

DEFINE_string(mock_socket_path, MockGuestSocketPath(), "Mock socket");

using namespace std::chrono_literals;

namespace cuttlefish {
namespace confui {
using namespace packet;

static std::mutex mtx;

template <typename... Args>
void print(Args&&... args) {
  std::lock_guard<std::mutex> lock(mtx);
  (cout << ... << std::forward<Args>(args));
  cout << endl;
  cout.flush();
}

/**
 * basic prompt flow:
 * (1) Without preemption
 *  send "kStart" with confirmation message
 *  wait kCliAck from the host service with the echoed command or error
 *  wait the confirmation/cancellation or error
 *  send kStop
 *  wait kCliAck from the host service with the echoed command
 *
 * (2) With preemption (e.g.)
 *  send "kStart" with confirmation message
 *  wait kCliAck from the host service with the echoed command
 *  wait the confirmation/cancellation (or perhaps reset?)
 *  send kSuspend  // when HAL is preempted
 *  wait kCliAck
 *  send kRestore  // when HAL resumes
 *  send kStop
 *
 * Note that perfect immitation of HAL should be deferred until
 * we have more understanding how the guest confirmation UI HAL
 * cooperates with other processes on the guest. This is a mock-
 * testing to see if the host service works fine or not
 */
bool ConfUiHal(const std::string socket_path) {
  auto server = SharedFD::SocketLocalClient(socket_path, false, SOCK_STREAM);
  if (!server->IsOpen()) {
    print("Server not open at ", socket_path);
    return false;
  }

  // Run this like:
  //  mock_cvd < ~/input.txt
  while (true) {
    std::string line;
    if (!std::getline(std::cin, line)) {
      break;  // end of input
    }
    if (line.empty()) {
      continue;
    }
    auto [cmd, flag, length, msg] = ParseFromString(line);
    HandleCmd(server, cmd, flag, length, msg);
  }

  std::cout << "Mock Tester is going to sleep not to break the Host server"
            << std::endl;
  std::cout << "The Host server needs logic to re-established for the broken "
               "connection with guest"
            << std::endl;

  while (true) {
    std::this_thread::sleep_for(15s);
  }
  server->Close();
  return true;
}
}  // namespace confui
}  // namespace cuttlefish

using namespace cuttlefish::confui;

int main(int argc, char* argv[]) {
  cuttlefish::DefaultSubprocessLogging(argv);
  google::ParseCommandLineFlags(&argc, &argv, true);
  ConfUiHal(FLAGS_mock_socket_path);
  return 0;
}
