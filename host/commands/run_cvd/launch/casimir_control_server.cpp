/*
 * Copyright 2023 The Android Open Source Project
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

#include "host/commands/run_cvd/launch/launch.h"

#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <fruit/fruit.h>

#include "common/libs/utils/files.h"
#include "common/libs/utils/result.h"
#include "host/commands/run_cvd/launch/grpc_socket_creator.h"
#include "host/libs/config/command_source.h"
#include "host/libs/config/known_paths.h"

namespace cuttlefish {
namespace {

class CasimirControlServer : public CommandSource {
 public:
  INJECT(
      CasimirControlServer(const CuttlefishConfig& config,
                           const CuttlefishConfig::InstanceSpecific& instance,
                           GrpcSocketCreator& grpc_socket))
      : config_(config), instance_(instance), grpc_socket_(grpc_socket) {}

  // CommandSource
  Result<std::vector<MonitorCommand>> Commands() override {
    Command casimir_control_server_cmd(CasimirControlServerBinary());
    casimir_control_server_cmd.AddParameter(
        "--grpc_uds_path=", grpc_socket_.CreateGrpcSocket(Name()));
    casimir_control_server_cmd.AddParameter("--casimir_rf_port=",
                                            config_.casimir_rf_port());

    std::vector<MonitorCommand> commands;
    commands.emplace_back(std::move(casimir_control_server_cmd));
    return commands;
  }

  // SetupFeature
  std::string Name() const override { return "CasimirControlServer"; }
  bool Enabled() const override {
    return config_.enable_host_nfc() && instance_.start_casimir();
  }

 private:
  std::unordered_set<SetupFeature*> Dependencies() const override { return {}; }
  Result<void> ResultSetup() override { return {}; }

  const CuttlefishConfig& config_;
  const CuttlefishConfig::InstanceSpecific& instance_;
  GrpcSocketCreator& grpc_socket_;
};

}  // namespace

fruit::Component<fruit::Required<const CuttlefishConfig,
                                 const CuttlefishConfig::InstanceSpecific,
                                 GrpcSocketCreator>>
CasimirControlServerComponent() {
  return fruit::createComponent()
      .addMultibinding<CommandSource, CasimirControlServer>()
      .addMultibinding<SetupFeature, CasimirControlServer>();
}

}  // namespace cuttlefish
