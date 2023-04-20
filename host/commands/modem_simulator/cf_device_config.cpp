/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include "common/libs/device_config/device_config.h"
#include "host/commands/modem_simulator/device_config.h"
#include "host/libs/config/cuttlefish_config.h"

// this file provide cuttlefish hooks
namespace cuttlefish {
namespace modem {

int DeviceConfig::host_id() {
  if (!cuttlefish::CuttlefishConfig::Get()) {
    return 1000;
  }
  auto config = cuttlefish::CuttlefishConfig::Get();
  auto instance = config->ForDefaultInstance();
  return instance.modem_simulator_host_id();
}

std::string DeviceConfig::PerInstancePath(const char* file_name) {
  if (!cuttlefish::CuttlefishConfig::Get()) {
      return "";
  }
  auto config = cuttlefish::CuttlefishConfig::Get();
  auto instance = config->ForDefaultInstance();
  return instance.PerInstancePath(file_name);
}

std::string DeviceConfig::DefaultHostArtifactsPath(const std::string& file) {
  return cuttlefish::DefaultHostArtifactsPath(file);
}

std::string DeviceConfig::ril_address_and_prefix() {
  auto device_config_helper = cuttlefish::DeviceConfigHelper::Get();
  if (!device_config_helper) {
      //return "100.127.30.1/23";
      return "2401:fa00:480:13d:21a:11ff:fee0:cf00/64";
  }
  const auto& ril_config = device_config_helper->GetDeviceConfig().ril_config();
  return ril_config.ipaddr() + "/" + std::to_string(ril_config.prefixlen());
};

std::string DeviceConfig::ril_gateway() {
  auto device_config_helper = cuttlefish::DeviceConfigHelper::Get();
  if (!device_config_helper) {
      //return "100.127.31.254";
      return "fe80::200:5eff:fe00:2aa";
  }
  const auto& ril_config = device_config_helper->GetDeviceConfig().ril_config();
  return ril_config.gateway();
}

std::string DeviceConfig::ril_dns() {
  auto device_config_helper = cuttlefish::DeviceConfigHelper::Get();
  if (!device_config_helper) {
      //return "8.8.4.4,8.8.8.8";
      //return "2001:4860:4860::64;2001:4860:4860::6464";
      return "2001:4860:4860::64,2001:4860:4860::6464"; // only first IP works
  }
  const auto& ril_config = device_config_helper->GetDeviceConfig().ril_config();
  return ril_config.dns();
}

std::ifstream DeviceConfig::open_ifstream_crossplat(const char* filename) {
    return std::ifstream(filename);
}

std::ofstream DeviceConfig::open_ofstream_crossplat(const char* filename, std::ios_base::openmode mode) {
    return std::ofstream(filename, mode);
}

}  // namespace modem
}  // namespace cuttlefish
