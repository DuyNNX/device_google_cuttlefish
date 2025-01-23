//
// Copyright (C) 2025 The Android Open Source Project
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

#include <vector>

namespace cuttlefish {

SensorsSocketPairCreator::SensorsSocketPairCreator() {};

std::string SensorsSocketPairCreator::Name() const {
  return "SensorsSocketPairCreator";
}

bool SensorsSocketPairCreator::Enabled() const {
  return webrtc_socket_->IsOpen() && sensors_simulator_socket_->IsOpen();
}

SharedFD& SensorsSocketPairCreator::GetSensorsSimConnector() {
  return webrtc_socket_;
}

SharedFD& SensorsSocketPairCreator::GetWebrtcConnector() {
  return sensors_simulator_socket_;
}

std::unordered_set<SetupFeature*> SensorsSocketPairCreator::Dependencies()
    const {
  return {};
}

Result<void> SensorsSocketPairCreator::ResultSetup() {
  CF_EXPECT(SharedFD::SocketPair(AF_UNIX, SOCK_STREAM, 0, &webrtc_socket_,
                                 &sensors_simulator_socket_));
  return {};
}

namespace {

class SensorsSimulator : public CommandSource {
 public:
  INJECT(SensorsSimulator(const CuttlefishConfig::InstanceSpecific& instance,
                          SensorsSocketPairCreator& sensors_socket_pair))
      : instance_(instance), sensors_socket_pair_(sensors_socket_pair) {}

  // CommandSource
  Result<std::vector<MonitorCommand>> Commands() override {
    std::string to_guest_pipe_path =
        instance_.PerInstanceInternalPath("sensors_fifo_vm.in");
    std::string from_guest_pipe_path =
        instance_.PerInstanceInternalPath("sensors_fifo_vm.out");
    unlink(to_guest_pipe_path.c_str());
    unlink(from_guest_pipe_path.c_str());
    auto to_guest_fd = CF_EXPECT(SharedFD::Fifo(to_guest_pipe_path, 0660));
    auto from_guest_fd = CF_EXPECT(SharedFD::Fifo(from_guest_pipe_path, 0660));
    auto sensors_simulator_cmd =
        Command(SensorsSimulatorBinary())
            .AddParameter("--sensors_in_fd=", from_guest_fd)
            .AddParameter("--sensors_out_fd=", to_guest_fd)
            .AddParameter("--webrtc_fd=",
                          sensors_socket_pair_.GetWebrtcConnector());
    std::vector<MonitorCommand> commands;
    commands.emplace_back(std::move(sensors_simulator_cmd));
    return commands;
  }

  // SetupFeature
  std::string Name() const override { return "SensorsSimulator"; }
  bool Enabled() const override { return true; }

 private:
  std::unordered_set<SetupFeature*> Dependencies() const override {
    return {static_cast<SetupFeature*>(&sensors_socket_pair_)};
  }
  Result<void> ResultSetup() override { return {}; }

  const CuttlefishConfig::InstanceSpecific& instance_;
  SensorsSocketPairCreator& sensors_socket_pair_;
};

}  // namespace

fruit::Component<
    fruit::Required<const CuttlefishConfig, SensorsSocketPairCreator>>
SensorsSimulatorComponent() {
  return fruit::createComponent()
      .addMultibinding<CommandSource, SensorsSimulator>()
      .addMultibinding<SetupFeature, SensorsSocketPairCreator>()
      .addMultibinding<SetupFeature, SensorsSimulator>();
}

}  // namespace cuttlefish
