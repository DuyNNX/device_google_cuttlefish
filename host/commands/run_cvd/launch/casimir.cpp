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

#include <string>
#include <unordered_set>
#include <utility>
#include <vector>

#include <fruit/fruit.h>

#include "common/libs/utils/result.h"
#include "host/commands/run_cvd/launch/log_tee_creator.h"
#include "host/libs/config/command_source.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/known_paths.h"

namespace cuttlefish {
namespace {

/// The casimir service provides NFC NCI and RF emulation
/// on Cuttlefish.
class Casimir : public CommandSource {
 public:
  INJECT(Casimir(const CuttlefishConfig& config,
                   const CuttlefishConfig::InstanceSpecific& instance,
                   LogTeeCreator& log_tee))
      : config_(config), instance_(instance), log_tee_(log_tee) {}

  // CommandSource
  Result<std::vector<MonitorCommand>> Commands() override {
    // Create the casimir command with the process_restarter
    // as runner to restart the service when it crashes.
    Command casimir(ProcessRestarterBinary());
    casimir.AddParameter("-when_killed");
    casimir.AddParameter("-when_dumped");
    casimir.AddParameter("-when_exited_with_failure");
    casimir.AddParameter("--");
    casimir.AddParameter(CasimirBinary());

    // Port configuration.
    casimir.AddParameter("--nci-port");
    casimir.AddParameter(config_.casimir_nci_port());

    // Add parameters from passthrough option --casimir-args
    for (auto const& arg : config_.casimir_args()) {
      if (!arg.empty()) {
        casimir.AddParameter(arg);
      }
    }

    std::vector<MonitorCommand> commands;
    commands.emplace_back(
        std::move(log_tee_.CreateLogTee(casimir, "casimir")));
    commands.emplace_back(std::move(casimir));
    return commands;
  }

  // SetupFeature
  std::string Name() const override { return "Casimir"; }
  bool Enabled() const override {
    return config_.enable_host_nfc_connector() && instance_.start_casimir();
  }

 private:
  std::unordered_set<SetupFeature*> Dependencies() const override { return {}; }
  Result<void> ResultSetup() override { return {}; }

  const CuttlefishConfig& config_;
  const CuttlefishConfig::InstanceSpecific& instance_;
  LogTeeCreator& log_tee_;
};

}  // namespace

fruit::Component<
    fruit::Required<const CuttlefishConfig,
                    const CuttlefishConfig::InstanceSpecific, LogTeeCreator>>
CasimirComponent() {
  return fruit::createComponent()
      .addMultibinding<CommandSource, Casimir>()
      .addMultibinding<SetupFeature, Casimir>();
}

}  // namespace cuttlefish
