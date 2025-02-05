/*
 * Copyright (C) 2025 The Android Open Source Project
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

#include <string>
#include <vector>

#include <android-base/logging.h>
#include <gflags/gflags.h>

#include "common/libs/fs/shared_fd.h"
#include "host/commands/sensors_simulator/sensors_simulator.h"
#include "host/libs/config/logging.h"

DEFINE_int32(sensors_in_fd, -1, "Sensors virtio-console from host to guest");
DEFINE_int32(sensors_out_fd, -1, "Sensors virtio-console from guest to host");
DEFINE_int32(webrtc_fd, -1, "A file descriptor to communicate with webrtc");

namespace cuttlefish {
namespace sensors {

namespace {

bool ParseWebrtcRequest(const std::string& req, int& mask, double& x, double& y,
                        double& z) {
  std::stringstream ss(req);
  char delimiter;
  if (!(ss >> mask >> delimiter) || delimiter != sensors::INNER_DELIM) {
    return false;
  }
  if (!(ss >> x >> delimiter) || delimiter != sensors::INNER_DELIM) {
    return false;
  }
  if (!(ss >> y >> delimiter) || delimiter != sensors::INNER_DELIM) {
    return false;
  }
  if (!(ss >> z)) {
    return false;
  }
  return true;
}

int SensorsSimulatorMain(int argc, char** argv) {
  DefaultSubprocessLogging(argv);
  gflags::ParseCommandLineFlags(&argc, &argv, true);
  auto webrtc_fd = SharedFD::Dup(FLAGS_webrtc_fd);
  close(FLAGS_webrtc_fd);
  if (!webrtc_fd->IsOpen()) {
    LOG(ERROR) << "Unable to connect webrtc: " << webrtc_fd->StrError();
  }

  auto webrtc_channel = new sensors::SensorsChannel(webrtc_fd, webrtc_fd);
  auto sensors_simulator = new sensors::SensorsSimulator();

  while (true) {
    int mask;
    double x, y, z;
    std::vector<char> rx_buf(128);

    webrtc_channel->Receive(rx_buf.data(), rx_buf.size());
    std::string req(rx_buf.data(), rx_buf.size());
    if (!ParseWebrtcRequest(req, mask, x, y, z)) {
      LOG(ERROR) << "Fail to parse the request from webrtc";
      continue;
    }
    sensors_simulator->RefreshSensors(x, y, z);
    auto message = sensors_simulator->GetSensorsData(mask);
    webrtc_channel->Send(message.data(), message.size());
  }

  return 0;
}

}  // namespace

}  // namespace sensors
}  // namespace cuttlefish

int main(int argc, char* argv[]) {
  return cuttlefish::sensors::SensorsSimulatorMain(argc, argv);
}