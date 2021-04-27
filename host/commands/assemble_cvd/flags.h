#pragma once

#include <cstdint>
#include <optional>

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
<<<<<<< HEAD   (c39a4d Snap for 7196367 from 15fce2fbb6b822e16468014dbc4d6e388640de)
    const std::string& assembly_dir,
    const std::string& instance_dir,
    int modem_simulator_count,
    const FetcherConfig& fetcher_config);
=======
    const std::string& instance_dir, int modem_simulator_count,
    KernelConfig kernel_config);
>>>>>>> BRANCH (925c8f Merge "Fix policy mapping for remote keymint")

std::string GetConfigFilePath(const CuttlefishConfig& config);
std::string GetCuttlefishEnvPath();

} // namespace cuttlefish
