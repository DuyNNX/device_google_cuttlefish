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

#pragma once

#include <pwd.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <optional>
#include <sstream>

#include "common/libs/fs/shared_fd.h"
#include "host/libs/allocd/request.h"

namespace cuttlefish {

constexpr char kEbtablesName[] = "ebtables";
constexpr char kEbtablesLegacyName[] = "ebtables-legacy";

// Wireless network prefix
constexpr char kWirelessIp[] = "192.168.96";
// Mobile network prefix
constexpr char kMobileIp[] = "192.168.97";
// permission bits for socket
constexpr int kSocketMode = 0666;

// struct for managing configuration state
struct WirelessNetworkConfig {
  bool has_broute_ipv4 = false;
  bool has_broute_ipv6 = false;
  bool has_tap = false;
  bool use_ebtables_legacy = false;
};

// struct for managing configuration state
struct GatewayConfig {
  bool has_gateway = false;
  bool has_dnsmasq = false;
  bool has_iptable = false;
};

int RunExternalCommand(std::string command);
std::optional<std::string> GetUserName(uid_t uid);

bool AddTapIface(std::string name);
bool CreateTap(std::string name);

bool BringUpIface(std::string name);
bool ShutdownIface(std::string name);

bool DestroyIface(std::string name);
bool DeleteIface(std::string name);

bool CreateBridge(std::string name);
bool DestroyBridge(std::string name);

bool CreateEbtables(std::string name, bool use_ipv, bool use_ebtables_legacy);
bool DestroyEbtables(std::string name, bool use_ipv4, bool use_ebtables_legacy);
bool EbtablesBroute(std::string name, bool use_ipv4, bool add,
                    bool use_ebtables_legacy);
bool EbtablesFilter(std::string name, bool use_ipv4, bool add,
                    bool use_ebtables_legacy);

bool CreateMobileIface(std::string name, uint16_t id, std::string ipaddr);
bool DestroyMobileIface(std::string name, uint16_t id, std::string ipaddr);

bool CreateWirelessIface(std::string name, bool has_ipv4_bridge,
                         bool has_ipv6_bridge, bool use_ebtables_legacy);
bool DestroyWirelessIface(std::string name, bool has_ipv4_bridge, bool use_ipv6,
                          bool use_ebtables_legacy);
void CleanupWirelessIface(std::string name,
                          const WirelessNetworkConfig& config);

bool IptableConfig(std::string network, bool add);

bool LinkTapToBridge(std::string tap_name, std::string bridge_name);

bool SetupBridgeGateway(std::string name, std::string ipaddr);
void CleanupBridgeGateway(std::string name, std::string ipaddr,
                          const GatewayConfig& config);

bool CreateWirelessBridgeIface(std::string name);
bool DestroyWirelessBridgeIface(std::string name);

bool AddGateway(std::string name, std::string gateway, std::string netmask);
bool DestroyGateway(std::string name, std::string gateway, std::string netmask);

bool StartDnsmasq(std::string bridge_name, std::string gateway,
                  std::string dhcp_range);
bool StopDnsmasq(std::string name);

}  // namespace cuttlefish
