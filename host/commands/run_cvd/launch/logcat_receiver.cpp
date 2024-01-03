//
// Copyright (C) 2019 The Android Open Source Project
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

#include <sys/syscall.h>

#include <string>

#ifdef CUTTLEFISH_HOST
#define ABSL_LOG_CHECK_H_ /* this header fights with android-base/logging.h */
#include "sandboxed_api/sandbox2/policy.h"
#include "sandboxed_api/sandbox2/policybuilder.h"
#endif
#include <fruit/fruit.h>

#include "common/libs/utils/files.h"
#include "common/libs/utils/result.h"
#include "host/libs/config/command_source.h"
#include "host/libs/config/config_utils.h"
#include "host/libs/config/known_paths.h"

namespace cuttlefish {

std::string LogcatInfo(const CuttlefishConfig::InstanceSpecific& instance) {
  return "Logcat output: " + instance.logcat_path();
}

Result<MonitorCommand> LogcatReceiver(
    const CuttlefishConfig& config,
    const CuttlefishConfig::InstanceSpecific& instance) {
  // Open the pipe here (from the launcher) to ensure the pipe is not deleted
  // due to the usage counters in the kernel reaching zero. If this is not
  // done and the logcat_receiver crashes for some reason the VMM may get
  // SIGPIPE.
  auto log_name = instance.logcat_pipe_name();
  auto cmd = Command(LogcatReceiverBinary())
      .AddParameter("-log_pipe_fd=", CF_EXPECT(SharedFD::Fifo(log_name, 0600)));
  if (config.host_sandbox()) {
    cmd.AddEnvironmentVariable("LD_LIBRARY_PATH", "/lib64");
    cmd.AddEnvironmentVariable("CUTTLEFISH_CONFIG_FILE", "/cuttlefish_config.json");
  }
#if defined(CUTTLEFISH_HOST) && defined(__linux__)
  LOG(ERROR) << config.AssemblyPath("cuttlefish_config.json");
  LOG(ERROR) << config.root_dir();
  MonitorCommand monitor_cmd = std::move(cmd);
  monitor_cmd.policy =
      sandbox2::PolicyBuilder()
          .AddLibrariesForBinary(LogcatReceiverBinary(), DefaultHostArtifactsPath("lib64"))
          .AddFileAt(DefaultHostArtifactsPath("lib64/libbase.so"), CurrentDirectory() + "/libbase.so")
          //.AddFile(LogcatReceiverBinary())
          //.AddFile("/lib/x86_64-linux-gnu/ld-linux-x86-64.so.2")
          .AddDirectory(DefaultHostArtifactsPath("lib64"))
          // TODO: schuffelen - fix directory
          .AddFileAt(DefaultHostArtifactsPath("lib64/libbase.so"), "/lib64/libbase.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libbase.so"), "/libbase.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libcuttlefish_fs.so"), "/lib64/libcuttlefish_fs.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libcuttlefish_fs.so"), "/libcuttlefish_fs.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libjsoncpp.so"), "/lib64/libjsoncpp.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libjsoncpp.so"), "/libjsoncpp.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/liblog.so"), "/lib64/liblog.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/liblog.so"), "/liblog.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libcuttlefish_utils.so"), "/lib64/libcuttlefish_utils.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libcuttlefish_utils.so"), "/libcuttlefish_utils.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libc++.so"), "/lib64/libc++.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libc++.so"), "/libc++.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/sandboxed_api_sandbox2.so"), "/lib64/sandboxed_api_sandbox2.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/sandboxed_api_sandbox2.so"), "/sandboxed_api_sandbox2.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libcrypto-host.so"), "/lib64/libcrypto-host.so")
          .AddFileAt(DefaultHostArtifactsPath("lib64/libcrypto-host.so"), "/libcrypto-host.so")
          .AllowRestartableSequences(sandbox2::PolicyBuilder::kAllowSlowFences)
          .AllowSyscall(__NR_prctl) // TODO: schuffelen - restrict
          .AllowSyscall(__NR_tgkill) // TODO: schuffelen - restrict
          //.AddDirectoryAt(DefaultHostArtifactsPath("lib64"), "/lib64")
          .AddDirectory(instance.PerInstanceLogPath(""), /* is_ro= */ false)
          .AddFileAt(config.AssemblyPath("cuttlefish_config.json"), "/cuttlefish_config.json")
          // TODO: schuffelen - fix
          .AddFileAt(config.AssemblyPath("cuttlefish_config.json"), "/tmp/270178/cvd_1/cuttlefish_assembly/cuttlefish_config.json")
          .AllowSafeFcntl()
          .AllowDynamicStartup()
          .AllowExit()
          .AllowGetPIDs()
          .AllowHandleSignals()
          .AllowGetRandom()
          .AllowMmap()
          .AllowOpen()
          .AllowRead()
          .AllowReadlink()
          .AllowWrite()
          .BuildOrDie();
#endif
  return monitor_cmd;
}

}  // namespace cuttlefish
