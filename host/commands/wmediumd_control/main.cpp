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

#include <android-base/logging.h>
#include <gflags/gflags.h>

#include <cstdlib>
#include <functional>
#include <iostream>
#include <string>
#include <unordered_map>
#include <vector>

#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/wmediumd_controller/wmediumd_controller.h"

const std::string usageMessage =
    "wmediumd control commandline utility\n\n"
    "  Usage: wmediumd_control [option] command [args...]\n\n"
    "  Commands:\n\n"
    "    set_snr mac1 mac2 snr\n"
    "      set SNR between two nodes. (0 <= snr <= 255)\n\n"
    "    reload_config [path]\n"
    "      force reload wmediumd configuration file\n\n"
    "      if path is not specified, reload current configuration file\n\n";

DEFINE_string(wmediumd_api_server, "",
              "Unix socket path of wmediumd api server");

const int kMacAddrStringSize = 17;

bool ValidMacAddr(const std::string& macAddr) {
  if (macAddr.size() != kMacAddrStringSize) return false;

  if (macAddr[2] != ':' || macAddr[5] != ':' || macAddr[8] != ':' ||
      macAddr[11] != ':' || macAddr[14] != ':') {
    return false;
  }

  for (int i = 0; i < kMacAddrStringSize; ++i) {
    if ((i - 2) % 3 == 0) continue;
    char c = macAddr[i];

    if (isupper(c)) {
      c = tolower(c);
    }

    if ((c < '0' || c > '9') && (c < 'a' || c > 'f')) return false;
  }

  return true;
}

bool HandleSetSnrCommand(std::shared_ptr<cuttlefish::WmediumdController> client,
                         const std::vector<std::string>& args) {
  if (args.size() != 4) {
    std::cout << "error: set_snr must provide 3 options" << std::endl;
    return false;
  }

  if (!ValidMacAddr(args[1])) {
    std::cout << "error: invalid mac address " << args[1] << std::endl;
    return false;
  }

  if (!ValidMacAddr(args[2])) {
    std::cout << "error: invalid mac address " << args[2] << std::endl;
    return false;
  }

  uint8_t snr = 0;
  char* endPtr;

  auto parseResult = strtol(args[3].c_str(), &endPtr, 10);

  if (endPtr != args[3].c_str() + args[3].size()) {
    std::cout << "error: cannot parse snr: " << args[3] << std::endl;
    return false;
  }

  if (parseResult < 0 || parseResult > 255) {
    std::cout << "error: snr exceeded range: " << args[3] << std::endl;
    return false;
  }

  snr = (uint8_t)parseResult;

  if (!client->SetSnr(args[1], args[2], snr)) {
    return false;
  }

  return true;
}

bool HandleReloadConfigCommand(
    std::shared_ptr<cuttlefish::WmediumdController> client,
    const std::vector<std::string>& args) {
  if (args.size() > 2) {
    std::cout << "error: reload_config must provide 0 or 1 option" << std::endl;
    return false;
  }

  if (args.size() == 2) {
    if (!client->ReloadConfig(args[1])) {
      return false;
    }
  } else {
    if (!client->ReloadConfig()) {
      return false;
    }
  }

  return true;
}

int main(int argc, char** argv) {
  gflags::SetUsageMessage(usageMessage);
  gflags::ParseCommandLineFlags(&argc, &argv, true);

  std::vector<std::string> args;

  for (int i = 1; i < argc; ++i) {
    args.push_back(argv[i]);
  }

  if (args.size() == 0) {
    std::cout << "error: you must prodive at least 1 argument" << std::endl;
    gflags::ShowUsageWithFlags(argv[0]);
    return -1;
  }

  std::string wmediumdApiServerPath(FLAGS_wmediumd_api_server);

  if (wmediumdApiServerPath == "") {
    const auto cuttlefishConfig = cuttlefish::CuttlefishConfig::Get();

    if (!cuttlefishConfig) {
      std::cout << "error: cannot get global cuttlefish config" << std::endl;
      return -1;
    }

    wmediumdApiServerPath = cuttlefishConfig->wmediumd_api_server();
  }

  auto client = cuttlefish::WmediumdController::New(wmediumdApiServerPath);

  if (!client) {
    std::cout << "error: cannot connect to " << wmediumdApiServerPath
              << std::endl;
    return -1;
  }

  auto commandMap = std::unordered_map<
      std::string,
      std::function<bool(std::shared_ptr<cuttlefish::WmediumdController>,
                         const std::vector<std::string>&)>>{{
      {"set_snr", HandleSetSnrCommand},
      {"reload_config", HandleReloadConfigCommand},
  }};

  if (commandMap.find(args[0]) == std::end(commandMap)) {
    std::cout << "error: command " << args[0] << " does not exist" << std::endl
              << std::endl;
    gflags::ShowUsageWithFlags(argv[0]);
    return -1;
  }

  if (!commandMap[args[0]](client, args)) {
    std::cout << "error: failed to execute command " << args[0] << std::endl
              << std::endl;
    gflags::ShowUsageWithFlags(argv[0]);
    return -1;
  }

  return 0;
}
