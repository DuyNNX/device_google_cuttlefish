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
static std::map<std::string, ConfUiCmd> gCmds = {
    {"unknown", ConfUiCmd::kUnknown},
    {"start", ConfUiCmd::kStart},
    {"stop", ConfUiCmd::kStop},
    {"cliack", ConfUiCmd::kCliAck},
    {"clirespond", ConfUiCmd::kCliRespond},
    {"abort", ConfUiCmd::kAbort},
    {"suspend", ConfUiCmd::kSuspend},
    {"restore", ConfUiCmd::kRestore}};

static std::map<std::string, bool> gIsRespond = {
    {"unknown", true},  {"start", false},     {"stop", false},
    {"cliack", true},   {"clirespond", true}, {"abort", false},
    {"suspend", false}, {"restore", false}};

ConfUiCmd GetCode(std::string s) {
  assert(gCmds.find(s) != gCmds.end());
  return gCmds[s];
}

using namespace packet;

std::string LeftTrim(const std::string& s, const std::string& whitespaces) {
  auto non_whitespace_pos = s.find_first_not_of(whitespaces);
  if (non_whitespace_pos == std::string::npos) {
    return "";
  }
  return s.substr(non_whitespace_pos);
}

ParseResult ParseFromString(const std::string& line) {
  // formats:
  // "start sid hello my pet"
  // or
  // "stop sid"
  // "sleep 20"
  // sid is the session_id in string
  // sleep tells mock to sleep

  std::stringstream ss(line);
  std::string cmd;
  ss >> cmd;
  if (cmd == "sleep") {
    std::uint32_t delay;
    ss >> delay;
    return {cmd, "", "", delay};
  }

  std::string session_id;
  ss >> session_id;

  std::string msg;
  if (cmd == "start") {
    ss.ignore();
    std::getline(ss, msg);
  }
  std::uint32_t len =
      static_cast<std::uint32_t>(session_id.size() + 1 + msg.size());
  return {cmd, session_id, msg, len};
}

std::ostream& operator<<(std::ostream& out, const Payload& p) {
  out << "[Payload Length = " << p.payload_length_ << "]";
  return out;
}

// static const int kReady = 100;
// static const int kWaitingResponse = 100;
/*
static bool RecvFromHost(cuttlefish::SharedFD server) {
  auto opted_pack = ReadPayload(server);
  if (!opted_pack) {
    std::cout << "Ack was expected but got nullopt.";
    exit(100);
  }
  auto [recv_session_id, type, recv_msg] = opted_pack.value();
  assert("session id does not matches" && recv_session_id == session_id);
  std::cout << "Server responded from session id " << recv_session_id
            << " --> " << recv_msg << endl;
  // check if it is an error

}
*/
/*
 * send a command
 * gets a response
 * if expected response, take next command
 * else show error and stop
 */
void HandleCmd(cuttlefish::SharedFD server, ConfUiCmd cmd,
               std::string session_id, std::string msg) {
  auto err_hand = [](unsigned long n) -> bool {
    cout << "error occurred with " << n << endl;
    return false;
  };
  if (cmd == GetCode("start") || cmd == GetCode("stop") ||
      cmd == GetCode("abort") || cmd == GetCode("suspend") ||
      cmd == GetCode("restore")) {
    cout << "Issuing command : " << ToString(cmd) << " with " << msg
         << " to session " << session_id << endl;
    SendCmd(server, err_hand, session_id, cmd, msg);
    return;
  }
  // start should take two: ack and response
  // stop, abort, suspend, restore need one ack

  if (cmd == GetCode("cliack")) {
    cout << "Waiting ack or response from the host server..." << endl;
    auto opted_ack = RecvConfUiMsg(server, err_hand);
    if (!opted_ack) {
      std::cout << "Ack was expected but got nullopt.";
      exit(100);
    }
    auto [recv_session_id, type, recv_msg] = opted_ack.value();
    assert("session id does not matches" && recv_session_id == session_id);
    std::cout << "Server responded from session id " << recv_session_id
              << " of type " << type << " --> " << recv_msg << endl;
    return;
  }

  if (cmd == GetCode("clirespond")) {
    auto opted_confirm = RecvConfUiMsg(server, err_hand);
    if (!opted_confirm) {
      cout << "responded nullopt" << endl;
      exit(100);
    }
    auto [recv_session_id, type, recv_msg] = opted_confirm.value();
    assert("session id does not matches" && recv_session_id == session_id);
    cout << "Client received an confirm/cancel: session(" << recv_session_id
         << "):"
         << " of type --> " << type << recv_msg << endl;
    return;
  }
}

}  // namespace confui
}  // namespace cuttlefish
