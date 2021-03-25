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

#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <cassert>
#include <chrono>
#include <iostream>
#include <mutex>
#include <optional>
#include <set>
#include <thread>
#include <vector>

#include <android-base/logging.h>
#include <gflags/gflags.h>

#include "common/libs/confui/confui.h"
#include "common/libs/fs/shared_fd.h"
#include "host/commands/kernel_log_monitor/utils.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/logging.h"

DEFINE_int32(confui_port, 6300,
             "Mock TCP port to Confirmation UI host service");

DEFINE_string(confui_addr, "127.0.0.1",
              "Mock TCP port to Confirmation UI host address");

DEFINE_string(confui_mock_socket, "", "Mock socket");

using std::cin;
using std::cout;
using std::endl;
using namespace std::chrono_literals;
using cuttlefish::confui::packet::ReadPayload;
using cuttlefish::confui::packet::WritePayload;

namespace cuttlefish {

std::mutex mtx;

template <typename... Args>
void print(Args&&... args) {
  std::lock_guard<std::mutex> lock(mtx);
  (cout << ... << std::forward<Args>(args));
  cout << endl;
  cout.flush();
}

int RunConfUiServer(const int port) {
  auto server = SharedFD::SocketLocalServer(port, SOCK_STREAM);
  CHECK(server->IsOpen()) << "Test Server is not open";
  print("Server fd ", server->GetFd());
  SharedFDSet read_set;
  std::vector<SharedFD> clients;

  print("Server started");
  while (true) {
    read_set.Zero();
    read_set.Set(server);
    for (auto& cli : clients) {
      read_set.Set(cli);
    }
    print("Server ", server->GetFd(), " ", "Going to Wait");
    int num_fds = Select(&read_set, nullptr, nullptr, nullptr);
    if (num_fds <= 0) {
      print("Select error");
      exit(3);
    } else {
      print("Server num_fds = ", num_fds);
    }

    if (read_set.IsSet(server)) {
      auto cli = SharedFD::Accept(*server);
      print("emplace ", cli->GetFd());
      clients.emplace_back(cli);
      continue;
    }
    print("Server code not here?");

    for (auto itr = read_set.begin(); itr != read_set.end(); itr++) {
      if (*itr == server || !read_set.IsSet(*itr)) {
        continue;
      }
      print("Server Handling Client FD #", (*itr)->GetFd());
      auto cli = *itr;
      auto retv = ReadPayload(cli);
      assert(retv);
      auto [p, msg] = retv.value();
      print("Server Received from client FD #", cli->GetFd(),
            " with cmd : ", static_cast<uint32_t>(p.cmd_), " ", msg);
      if (msg == "stop") {
        auto itr2del = std::find(clients.begin(), clients.end(), cli);
        clients.erase(itr2del);
        cli->Close();
      }
    }

    print("Server Loop Done");
  }
  return 0;
};

int RunConfUiClient(const int port, std::uint32_t val, int wait) {
  SharedFD server_socket;
  std::this_thread::sleep_for(
      std::chrono::operator""s((unsigned long long)wait * 2));

  std::uint32_t value = 50 * val;
  {
    print("Client #", val, " starting");
    server_socket = SharedFD::SocketLocalClient(port, SOCK_STREAM);
    print("Client #", val, " started");
  }
  for (std::uint32_t i = 0; i != 5; i++) {
    std::this_thread::sleep_for(1s);
    std::uint32_t v = value + i;
    print("Client #", val, " sending ", "Hello To Sophia! ", v);
    // server_socket->Write(&v, sizeof(std::uint32_t));
    WritePayload(server_socket, 10, false,
                 "Hello To Sophia! " + std::to_string(v));
  }

  print("Client #", val, " sending stop ");
  WritePayload(server_socket, 20, false, "stop");
  server_socket->Close();

  return 0;
}

bool ConfUiHal(const std::string socket_path, std::string msg) {
  auto server = SharedFD::SocketLocalClient(socket_path, false, SOCK_STREAM);
  if (!server->IsOpen()) {
    print("Server not open at ", socket_path);
    return false;
  }
  print("I am sending ", msg, " of length ", msg.size());
  server->Send(msg.c_str(), 6, 0);
  server->Close();
  return true;
}

}  // namespace cuttlefish

int main(int argc, char* argv[]) {
  cuttlefish::DefaultSubprocessLogging(argv);
  google::ParseCommandLineFlags(&argc, &argv, true);

  auto serv_thread =
      std::thread(cuttlefish::RunConfUiServer, FLAGS_confui_port);
  auto cli_thread0 =
      std::thread(cuttlefish::RunConfUiClient, FLAGS_confui_port, 1, 0);
  auto cli_thread1 =
      std::thread(cuttlefish::RunConfUiClient, FLAGS_confui_port, 2, 2);
  auto cli_thread2 =
      std::thread(cuttlefish::RunConfUiClient, FLAGS_confui_port, 3, 4);
  cli_thread0.join();
  cli_thread1.join();
  cli_thread2.join();
  serv_thread.join();
  cuttlefish::print("joined all threads");

  /*
  auto config = cuttlefish::CuttlefishConfig::Get();
  auto instance = config->ForDefaultInstance();
  std::string mock_socket_path = instance.confui_mock_guest_socket_path();
  if (!FLAGS_confui_mock_socket.empty()) {
    mock_socket_path = FLAGS_confui_mock_socket;
  }
  cout << mock_socket_path << endl;

  auto c0 = std::thread(cuttlefish::ConfUiHal, mock_socket_path, "hello!");
  c0.join();
  cout << "Bye" << endl;
  */
  return 0;
}
