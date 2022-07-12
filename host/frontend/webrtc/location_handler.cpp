/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include "host/frontend/webrtc/location_handler.h"
#include <android-base/logging.h>
#include <unistd.h>
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/location/GnssClient.h"

#include <sstream>
#include <vector>
using namespace std;

namespace cuttlefish {
namespace webrtc_streaming {

LocationHandler::LocationHandler(
    std::function<void(const uint8_t *, size_t)> send_to_client) {
  LOG(INFO) << "ENTER LocationHandler constructor";
}

LocationHandler::~LocationHandler() {
  LOG(INFO) << "ENTER LocationHandler destructor";
}

void LocationHandler::handleSetLocMessage(const uint8_t *msg, size_t len) {
  LOG(INFO) << "ENTER LocationHandler handleMessage";
  LOG(INFO) << msg << " :: " << len;

  vector<string> inputs;
  stringstream s_stream;
  s_stream << msg;
  while (s_stream.good()) {
    string substr;
    getline(s_stream, substr, ',');
    inputs.push_back(substr);
  }
  for (int i = 0; i < inputs.size(); i++) {
    LOG(INFO) << inputs.at(i);
  }
  std::string longitude = inputs.at(0);
  std::string latitude = inputs.at(1);
  std::string elevation = inputs.at(2);

  auto config = CuttlefishConfig::Get();
  // CF_EXPECT(config != nullptr, "Failed to obtain config singleton");
  if (!config) {
    LOG(ERROR) << "Failed to obtain config object";
    return;
  }
  auto instance = config->ForDefaultInstance();
  auto server_port = instance.gnss_grpc_proxy_server_port();
  std::string socket_name =
      std::string("localhost:") + std::to_string(server_port);
  GnssClient gpsclient(
      grpc::CreateChannel(socket_name, grpc::InsecureChannelCredentials()));
  std::string timestamp = " ";
  std::string formatted_location =
      gpsclient.FormatGps(latitude, longitude, elevation, timestamp, true);
  auto reply = gpsclient.SendSingleGpsLoc(formatted_location);
  LOG(INFO) << "Server port: " << server_port << " socket: " << socket_name
            << std::endl;
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
