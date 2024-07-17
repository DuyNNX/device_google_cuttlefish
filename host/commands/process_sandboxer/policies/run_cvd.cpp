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

#include <absl/strings/str_cat.h>
#include <absl/strings/str_replace.h>
#include <sandboxed_api/sandbox2/allow_all_syscalls.h>
#include <sandboxed_api/sandbox2/policybuilder.h>
#include <sandboxed_api/util/path.h>

using absl::StrCat;
using absl::StrReplaceAll;
using sapi::file::JoinPath;

namespace cuttlefish {
namespace process_sandboxer {

sandbox2::PolicyBuilder RunCvdPolicy(const HostInfo& host) {
  auto sandboxer_proxy =
      JoinPath(host.artifacts_path, "bin", "sandboxer_proxy");
  auto exe = JoinPath(host.artifacts_path, "bin", "run_cvd");
  return BaselinePolicy(host, exe)
      .AddDirectory(host.runtime_dir, /* is_ro= */ false)
      .AddFile(host.cuttlefish_config_path)
      .AddFile("/dev/net/tun", /* is_ro= */ false)
      .AddFileAt(sandboxer_proxy,
                 "/usr/lib/cuttlefish-common/bin/capability_query.py")
      .AddFileAt(sandboxer_proxy, "/bin/bash")
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "adb_connector"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "casimir_control_server"))
      .AddFileAt(sandboxer_proxy, JoinPath(host.artifacts_path, "bin",
                                           "control_env_proxy_server"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "crosvm"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "echo_server"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "gnss_grpc_proxy"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "kernel_log_monitor"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "log_tee"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "logcat_receiver"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "metrics"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "modem_simulator"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "netsimd"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "openwrt_control_server"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "operator_proxy"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "process_restarter"))
      .AddFileAt(sandboxer_proxy, JoinPath(host.artifacts_path, "bin",
                                           "screen_recording_server"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "secure_env"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "socket_vsock_proxy"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "tcp_connector"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "tombstone_receiver"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "webRTC"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "wmediumd"))
      .AddFileAt(sandboxer_proxy,
                 JoinPath(host.artifacts_path, "bin", "wmediumd_gen_config"))
      .AddDirectory(host.environments_dir)
      .AddDirectory(host.environments_uds_dir, false)
      .AddDirectory(host.instance_uds_dir, false)
      // The UID inside the sandbox2 namespaces is always 1000.
      .AddDirectoryAt(
          host.environments_uds_dir,
          StrReplaceAll(host.environments_uds_dir,
                        {{StrCat("cf_env_", getuid()), "cf_env_1000"}}),
          false)
      .AddDirectoryAt(
          host.instance_uds_dir,
          StrReplaceAll(host.instance_uds_dir,
                        {{StrCat("cf_avd_", getuid()), "cf_avd_1000"}}),
          false)
      // TODO(schuffelen): Write a system call policy. As written, this only
      // uses the namespacing features of sandbox2, ignoring the seccomp
      // features.
      .DefaultAction(sandbox2::AllowAllSyscalls{});
}

}  // namespace process_sandboxer
}  // namespace cuttlefish
