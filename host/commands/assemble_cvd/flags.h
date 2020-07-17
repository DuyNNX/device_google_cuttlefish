#pragma once

#include <cstdint>
#include <optional>

#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/fetcher_config.h"

const cuttlefish::CuttlefishConfig* InitFilesystemAndCreateConfig(
    int* argc, char*** argv, cuttlefish::FetcherConfig config);
std::string GetConfigFilePath(const cuttlefish::CuttlefishConfig& config);

struct IfaceData {
  std::string name;
  uint32_t session_id;
  uint32_t resource_id;
};

struct IfaceConfig {
  IfaceData mobile_tap;
  IfaceData wireless_tap;
};

std::optional<IfaceConfig> RequestIfaces();
