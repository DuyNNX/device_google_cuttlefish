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

#include "host/commands/run_cvd/launch.h"

#include <android-base/logging.h>
#include <string.h>
#include <sstream>
#include <string>
#include <unordered_set>
#include <utility>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/subprocess.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/known_paths.h"
#include "host/libs/config/modem_simulator_config.h"

namespace cuttlefish {

static bool StopModemSimulator(int id) {
  std::string socket_name = "modem_simulator" + std::to_string(id);
  auto monitor_sock =
      SharedFD::SocketLocalClient(socket_name, true, SOCK_STREAM);
  if (!monitor_sock->IsOpen()) {
    LOG(ERROR) << "The connection to modem simulator is closed";
    return false;
  }
  std::string msg("STOP");
  if (monitor_sock->Write(msg.data(), msg.size()) < 0) {
    monitor_sock->Close();
    LOG(ERROR) << "Failed to send 'STOP' to modem simulator";
    return false;
  }
  char buf[64] = {0};
  if (monitor_sock->Read(buf, sizeof(buf)) <= 0) {
    monitor_sock->Close();
    LOG(ERROR) << "Failed to read message from modem simulator";
    return false;
  }
  if (strcmp(buf, "OK")) {
    monitor_sock->Close();
    LOG(ERROR) << "Read '" << buf << "' instead of 'OK' from modem simulator";
    return false;
  }

  return true;
}

class ModemSimulator : public CommandSource {
 public:
  INJECT(ModemSimulator(const ModemSimulatorConfig& config,
                        const CuttlefishConfig::InstanceSpecific& instance))
      : config_(config), instance_(instance) {}

  // CommandSource
  std::vector<Command> Commands() override {
    Command cmd(ModemSimulatorBinary(), [this](Subprocess* proc) {
      auto stopped = StopModemSimulator(instance_.modem_simulator_host_id());
      if (stopped) {
        return StopperResult::kStopSuccess;
      }
      LOG(WARNING) << "Failed to stop modem simulator nicely, "
                   << "attempting to KILL";
      return KillSubprocess(proc) == StopperResult::kStopSuccess
                 ? StopperResult::kStopCrash
                 : StopperResult::kStopFailure;
    });

    cmd.AddParameter("-sim_type=", config_.SimType());
    cmd.AddParameter("-server_fds=");
    bool first_socket = true;
    for (const auto& socket : sockets_) {
      if (!first_socket) {
        cmd.AppendToLastParameter(",");
      }
      cmd.AppendToLastParameter(socket);
      first_socket = false;
    }

    std::vector<Command> commands;
    commands.emplace_back(std::move(cmd));
    return commands;
  }

  // Feature
  bool Enabled() const override {
    if (!config_.Enable()) {
      LOG(DEBUG) << "Modem simulator not enabled";
    }
    return config_.Enable();
  }
  std::string Name() const override { return "ModemSimulator"; }
  std::unordered_set<Feature*> Dependencies() const override { return {}; }

 protected:
  bool Setup() override {
    if (config_.NumModems() > 3 /* max value */ || config_.NumModems() < 0) {
      LOG(ERROR)
          << "Modem simulator instance number should range between 1 and 3";
      return false;
    }
    auto ports = instance_.modem_simulator_ports();
    for (int i = 0; i < config_.NumModems(); ++i) {
      auto pos = ports.find(',');
      auto temp = (pos != std::string::npos) ? ports.substr(0, pos) : ports;
      auto port = std::stoi(temp);
      ports = ports.substr(pos + 1);

      auto socket = SharedFD::VsockServer(port, SOCK_STREAM);
      CHECK(socket->IsOpen())
          << "Unable to create modem simulator server socket: "
          << socket->StrError();
      sockets_.push_back(socket);
    }
    return true;
  }

 private:
  const ModemSimulatorConfig& config_;
  const CuttlefishConfig::InstanceSpecific& instance_;
  std::vector<SharedFD> sockets_;
};

fruit::Component<fruit::Required<const ModemSimulatorConfig,
                                 const CuttlefishConfig::InstanceSpecific>>
launchModemComponent() {
  return fruit::createComponent()
      .addMultibinding<CommandSource, ModemSimulator>()
      .addMultibinding<Feature, ModemSimulator>();
}

}  // namespace cuttlefish
