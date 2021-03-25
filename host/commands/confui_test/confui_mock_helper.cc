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

namespace cuttlefish {
namespace confui {
static std::map<std::string, std::uint32_t> gCmds = {
    {"unknown", 100}, {"start", 111},      {"stop", 112},
    {"cliack", 113},  {"clirespond", 114}, {"abort", 115},
    {"suspend", 116}, {"restore", 117},    {"sleep", 300}  // user sleep
};

static std::map<std::string, bool> gIsRespond = {
    {"unknown", true},  {"start", false},     {"stop", false},
    {"cliack", true},   {"clirespond", true}, {"abort", false},
    {"suspend", false}, {"restore", false}};

std::uint32_t GetCode(std::string s) {
  assert(gCmds.find(s) != gCmds.end());
  return gCmds[s];
}

std::string ToCmd(std::uint32_t n) {
  for (auto e : gCmds) {
    if (e.second == n) {
      return e.first;
    }
  }
  assert("no match cmd" && 0);
  return "not reaching here";
}

std::string ToCmd(ConfUiCmd n) {
  return ToCmd(std::underlying_type_t<ConfUiCmd>(n));
}

using namespace packet;

std::tuple<std::string, bool, std::uint32_t, std::string> ParseFromString(
    const std::string& line) {
  // formats:
  // "start false hello my pet"
  // or
  // "stop"
  // "sleep 20"

  std::stringstream ss(line);

  std::string cmd;
  ss >> cmd;
  if (cmd == "sleep") {
    std::uint32_t delay;
    ss >> delay;
    return {cmd, false, delay, ""};
  }

  assert(gIsRespond.find(cmd) != gIsRespond.end());
  bool f = gIsRespond[cmd];

  std::uint32_t p_length = 0;
  std::string msg;
  if (cmd == "start") {
    ss.ignore();
    std::getline(ss, msg);
    p_length = msg.size();
  }
  return {cmd, f, p_length, msg};
}

std::ostream& operator<<(std::ostream& out, const Payload& p) {
  out << p.cmd_ << " " << (p.is_response_ ? "true" : "false") << " "
      << p.payload_length_;
  return out;
}

void HandleCmd(cuttlefish::SharedFD server, std::string cmd, bool f,
               std::uint32_t len, std::string msg) {
  if (cmd == "sleep") {
    cout << "sleep for " << len << " seconds" << endl;
    std::this_thread::sleep_for(operator""s((unsigned long long)len));
    return;
  }

  if (cmd == "start" || cmd == "stop" || cmd == "abort" || cmd == "restore") {
    cout << "Issuing command : " << cmd << "(" << GetCode(cmd) << ") with "
         << msg << " of length " << len << endl;
    WritePayload(server, GetCode(cmd), f, msg);
    return;
  }

  if (cmd == "cliack") {
    cout << "Waiting ack or response from the host server..." << endl;
    auto opted_ack = ReadPayload(server);
    if (!opted_ack) {
      std::cout << "Ack was expected but got nullopt.";
      exit(100);
    }
    auto [head, recv_msg] = opted_ack.value();
    std::cout << "An empty message for now means ack'ed" << endl
              << "Server responded with: " << recv_msg << endl;
    return;
  }

  if (cmd == "clirespond") {
    auto opted_confirm = ReadPayload(server);
    if (!opted_confirm) {
      cout << "responded nullopt" << endl;
      exit(100);
    }
    auto [head, recv_msg] = opted_confirm.value();
    cout << "Client received an confirm/cancel: " << recv_msg << endl;
    return;
  }

  std::cout << "cmd unhandled? " << cmd << endl;
}

}  // namespace confui
}  // namespace cuttlefish
