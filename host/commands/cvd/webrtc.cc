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

#include <string>

#include <android-base/logging.h>

#include "host/commands/cvd/webrtc.h"

#include "common/libs/utils/subprocess.h"
#include "host/commands/cvd/fleet.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/host_tools_version.h"
#include "host/libs/config/known_paths.h"

namespace cuttlefish {

namespace {

bool HostToolsUpdated() {
  if (cuttlefish::CuttlefishConfig::ConfigExists()) {
    auto config = cuttlefish::CuttlefishConfig::Get();
    if (config) {
      auto current_tools = cuttlefish::HostToolsCrc();
      auto last_tools = config->host_tools_version();
      return current_tools != last_tools;
    }
  }
  return false;
}

bool StopWebRtcSigServer() {
  if (!RunningInstances().empty()) {
    LOG(ERROR) << "Unable to stop WebRTC signaling server when instances are "
                  "running. Try `cvd stop`";
    return false;
  }

  CHECK(std::system("pkill webrtc_operator") == 0)
      << "Unable to kill webrtc_operator";
  return true;
}

}  // namespace

bool StartWebRtcSigServer(const std::string& addr, int port, bool secure,
                          const std::string& webrtc_assets_dir,
                          const std::string& webrtc_certs_dir) {
  int pgrep_return = std::system("pgrep webrtc_operator >/dev/null 2>&1");

  // If WebRTC signaling server is running...
  if (pgrep_return == 0) {
    // If config port or addr changed, restart it.
    auto config = cuttlefish::CuttlefishConfig::Get();
    if (config && (config->sig_server_port() != port ||
                   config->sig_server_address() != addr)) {
      LOG(INFO)
          << "WebRTC signaling server address/port changed; restarting...";
    } else if (HostToolsUpdated()) {
      LOG(INFO) << "cvd host tools have changed; restarting WebRTC signaling "
                   "server...";
    } else {
      // No need to restart since host tools haven't changed.
      LOG(INFO) << "WebRTC signaling server already running.";
      return true;
    }
    CHECK(StopWebRtcSigServer());
  }

  LOG(INFO) << "Starting WebRTC signaling server.";
  Command command(WebRtcSigServerBinary());
  command.AddParameter("-assets_dir=", webrtc_assets_dir);
  command.AddParameter("-use_secure_http=", secure ? "true" : "false");
  if (!webrtc_certs_dir.empty()) {
    command.AddParameter("-certs_dir=", webrtc_certs_dir);
  }
  command.AddParameter("-http_server_port=", port);
  SubprocessOptions options;
  options.ExitWithParent(false);
  command.Start(options);
  return true;
}

}  // namespace cuttlefish
