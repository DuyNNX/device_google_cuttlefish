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

#include <map>
#include <string>
#include <vector>

#include <android-base/logging.h>

#include "host/commands/cvd/fleet.h"

#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/shared_select.h"
#include "host/commands/run_cvd/runner_defs.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {

namespace {

bool InstanceRunningInternal(const std::string& monitor_path) {
  // TODO(b/194339144): Deduplicate this logic with `cvd status`
  auto monitor_socket = SharedFD::SocketLocalClient(monitor_path.c_str(), false,
                                                    SOCK_STREAM, /*timeout=*/1);
  if (!monitor_socket->IsOpen()) return false;

  auto request = LauncherAction::kStatus;
  if (monitor_socket->Send(&request, sizeof(request), 0) <= 0) return false;

  // Perform a select with a timeout to guard against launcher hanging.
  SharedFDSet read_set;
  read_set.Set(monitor_socket);
  struct timeval timeout = {1, 0};
  if (Select(&read_set, nullptr, nullptr, &timeout) <= 0) return false;

  LauncherResponse response;
  if (monitor_socket->Recv(&response, sizeof(response), 0) <= 0) return false;
  return response == LauncherResponse::kSuccess;
}

}  // namespace

bool InstanceRunning(const std::string& instance_name) {
  auto config = cuttlefish::CuttlefishConfig::Get();
  if (!config) {
    return false;
  }

  std::string monitor_path;
  for (const auto& instance : config->Instances()) {
    if (instance.instance_name() == instance_name) {
      monitor_path = instance.launcher_monitor_socket_path();
    }
  }
  CHECK(!monitor_path.empty()) << "Unknown instance " << instance_name;

  return InstanceRunningInternal(monitor_path);
}

std::map<std::string, InstanceState> AllInstanceStates() {
  auto config = cuttlefish::CuttlefishConfig::Get();
  CHECK(config) << "Unable to get config";

  std::map<std::string, InstanceState> result;
  for (const auto& instance : config->Instances()) {
    result[instance.instance_name()] =
        InstanceRunningInternal(instance.launcher_monitor_socket_path())
            ? InstanceState::kRunning
            : InstanceState::kStopped;
  }
  return result;
}

std::vector<std::string> AllInstances() {
  auto config = cuttlefish::CuttlefishConfig::Get();
  CHECK(config) << "Unable to get config";

  std::vector<std::string> result;
  for (const auto& instance : config->Instances()) {
    result.push_back(instance.instance_name());
  }
  return result;
}

std::vector<std::string> RunningInstances() {
  std::vector<std::string> result;
  for (auto const& instance : AllInstanceStates()) {
    if (instance.second == InstanceState::kRunning) {
      result.push_back(instance.first);
    }
  }
  return result;
}

}  // namespace cuttlefish
