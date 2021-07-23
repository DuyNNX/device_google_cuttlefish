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

#include <inttypes.h>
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

bool HostToolsUpdated(const CuttlefishConfig* last_config) {
  if (last_config) {
    auto current_tools = cuttlefish::HostToolsCrc();
    auto last_tools = last_config->host_tools_version();
    return current_tools != last_tools;
  }
  return false;
}

bool StopWebRtcSigServer(const CuttlefishConfig* config, int64_t pid) {
  if (!RunningInstances(config).empty()) {
    LOG(ERROR) << "Unable to stop WebRTC signaling server when instances are "
                  "running. Try `cvd stop`";
    return false;
  }

  std::ostringstream kill_str;
  kill_str << "kill -9 " << pid;
  CHECK(std::system(kill_str.str().c_str()) == 0)
      << "Unable to kill webrtc_operator";
  return true;
}

}  // namespace

bool StartWebRtcSigServer(const CuttlefishConfig* config,
                          const std::string& addr, int port, bool secure,
                          const std::string& webrtc_assets_dir,
                          const std::string& webrtc_certs_dir) {
  // If WebRTC signaling server is running then possibly restart it.
  std::ostringstream lsof_str;
  lsof_str << "lsof -c webrtc_operator -a -t -i @" << addr << ":" << port;
  std::shared_ptr<FILE> lsof_out(popen(lsof_str.str().c_str(), "r"), pclose);
  CHECK(lsof_out) << "lsof for webrtc_operator failed: " << strerror(errno);
  int64_t pid = 0;
  int lsof_result = fscanf(lsof_out.get(), "%" PRId64, &pid);
  CHECK(lsof_result == 1 || lsof_result == EOF)
      << "Unable to read lsof for webrtc_operator";
  if (lsof_result == 1) {
    if (!HostToolsUpdated(config)) {
      LOG(INFO) << "WebRTC signaling server already running.";
      return true;
    }
    LOG(INFO)
        << "cvd host tools have changed; restarting WebRTC signaling server...";
    CHECK(StopWebRtcSigServer(config, pid));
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
