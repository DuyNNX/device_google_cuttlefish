//
// Copyright (C) 2024 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "host/commands/run_cvd/launch/launch.h"

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/subprocess.h"
#include "host/libs/config/command_source.h"
#include "host/libs/config/known_paths.h"

namespace cuttlefish {

std::optional<MonitorCommand> VhalProxyServer(
    const CuttlefishConfig& config,
    const CuttlefishConfig::InstanceSpecific& instance) {
  if (!instance.start_vhal_proxy_server()) {
    return {};
  }
  Command command = Command(VhalProxyServerBinary())
                        .AddParameter(VhalProxyServerConfig())
                        .AddParameter(config.vhal_proxy_server_port());
  if (instance.vhost_user_vsock()) {
    std::string vhost_user_vsock_addr = SharedFD::GetVhostUserVsockServerAddr(
        config.vhal_proxy_server_port(), instance.vsock_guest_cid());
    command.AddParameter(vhost_user_vsock_addr);
  }
  return command;
}

}  // namespace cuttlefish
