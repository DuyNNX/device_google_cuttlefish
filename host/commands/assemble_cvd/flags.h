#pragma once

#include <cstdint>
#include <optional>
#include <vector>

#include "common/libs/utils/environment.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/fetcher_config.h"

namespace cuttlefish {

struct KernelConfig {
  Arch target_arch;
  bool bootconfig_supported;
};

bool ParseCommandLineFlags(int* argc, char*** argv,
                           KernelConfig* kernel_config);
// Must be called after ParseCommandLineFlags.
CuttlefishConfig InitializeCuttlefishConfiguration(
    const std::string& instance_dir, int modem_simulator_count,
    KernelConfig kernel_config);

std::string GetConfigFilePath(const CuttlefishConfig& config);
std::string GetCuttlefishEnvPath();

class FlagFeature {
public:
  FlagFeature() = default;
  virtual ~FlagFeature() = default;

  /**
   * Other FlagFeature* instances whose UpdateFlagDefaults must be called before
   * UpdateFlagDefaults is called on this instance.
   */
  std::vector<FlagFeature*> UpdateFlagDefaultsDependencies() = 0;
  virtual void UpdateFlagDefaults() = 0;

  virtual void FlagsToConfig(CuttlefishConfig&) = 0;
  virtual void FlagsToInstanceConfig(CuttlefishConfig::InstanceSpecific&) = 0;
};

} // namespace cuttlefish
