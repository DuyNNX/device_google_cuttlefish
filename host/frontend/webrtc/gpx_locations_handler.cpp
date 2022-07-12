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

#include "host/frontend/webrtc/gpx_locations_handler.h"
#include <android-base/logging.h>
#include <unistd.h>
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/location/GnssClient.h"
#include "host/libs/location/GpxParser.h"
#include "string.h"

#include <sstream>
#include <vector>

// TODO: review that
#include <chrono>
#include <iostream>
#include <thread>

using namespace std;

namespace cuttlefish {
namespace webrtc_streaming {

GpxLocationsHandler::GpxLocationsHandler(
    std::function<void(const uint8_t *, size_t)> send_to_client) {
  LOG(INFO) << "ENTER GpxLocationsHandler constructor";
}

GpxLocationsHandler::~GpxLocationsHandler() {
  LOG(INFO) << "ENTER GpxLocationsHandler destructor";
}

void GpxLocationsHandler::handleSetLocMessage(const uint8_t *msg, size_t len) {
  LOG(INFO) << "ENTER GpxLocationsHandler handleMessage";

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

  GpsFixArray gps_locations;
  std::string error;
  bool isOk = false;

  LOG(INFO) << "Server port: " << server_port << " socket: " << socket_name
            << std::endl;

  isOk = GpxParser::parseString((const char *)&msg[0], 100, &gps_locations,
                                &error);

  LOG(INFO) << "Number of parsed points: " << gps_locations.size() << std::endl;

  if (!isOk) {
    LOG(ERROR) << " Parsing Error: " << error << std::endl;
  }

  for (auto itr : gps_locations) {
    std::string timestamp = " ";
    std::string latitude = std::to_string(itr.latitude);
    std::string longitude = std::to_string(itr.longitude);
    std::string elevation = std::to_string(itr.elevation);

    std::string formatted_location =
        gpsclient.FormatGps(latitude, longitude, elevation, timestamp, true);
    auto reply = gpsclient.SendSingleGpsLoc(formatted_location);
    // 1 sec delay : TODO: fix it to variable length
    int delay = (int)(1000 * 1);
    std::this_thread::sleep_for(std::chrono::milliseconds(delay));
  }
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
