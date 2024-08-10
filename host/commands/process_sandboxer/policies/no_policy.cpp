/*
 * Copyright (C) 2024 The Android Open Source Project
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
#include "host/commands/process_sandboxer/policies.h"

#include <set>
#include <string>

namespace cuttlefish::process_sandboxer {

// TODO(schuffelen): Reduce this list down to only `crosvm`
// Note that executables launched by executables listed here won't be tracked at
// all.
std::set<std::string> NoPolicy(const HostInfo& host) {
  return {
      "/bin/bash",
      "/usr/bin/lsof",
      "/usr/bin/mv",
      "/usr/lib/cuttlefish-common/bin/capability_query.py",
      host.HostToolExe("avbtool"),
      host.HostToolExe("casimir"),
      host.HostToolExe("casimir_control_server"),
      host.HostToolExe("control_env_proxy_server"),
      host.HostToolExe("crosvm"),
      host.HostToolExe("echo_server"),
      host.HostToolExe("extract-ikconfig"),
      host.HostToolExe("gnss_grpc_proxy"),
      host.HostToolExe("metrics"),
      host.HostToolExe("mkenvimage_slim"),
      host.HostToolExe("netsimd"),
      host.HostToolExe("newfs_msdos"),
      host.HostToolExe("openwrt_control_server"),
      host.HostToolExe("operator_proxy"),
      host.HostToolExe("root-canal"),
      host.HostToolExe("simg2img"),
      host.HostToolExe("tombstone_receiver"),
      host.HostToolExe("vhost_device_vsock"),
      host.HostToolExe("webrtc_operator"),
      host.HostToolExe("wmediumd"),
      host.HostToolExe("wmediumd_gen_config"),
  };
}

}  // namespace cuttlefish::process_sandboxer
