/*
 * Copyright (C) 2018 The Android Open Source Project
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

#include "Request.h"
#include "Response.h"
#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

constexpr char default_location[] = "/tmp/cttlfsh_allocd.sock";
constexpr char ebtables_name[] = "ebtables";
constexpr char wireless_ip[] = "192.168.96";
constexpr char mobile_ip[] = "192.168.97";
constexpr int socket_mode = 0666;

bool add_gateway(std::string name, std::string gateway, std::string netmask);
bool add_tap_iface(std::string name);
bool bring_up_iface(std::string name);
bool create_bridge(std::string name);
bool create_ebtables(std::string name, bool use_ipv4);
bool create_tap(std::string name);
bool create_wireless_interface(std::string name, bool use_ipv4, bool use_ipv6);
bool delete_iface(std::string name);
bool destroy_ebtables(std::string name, bool use_ipv4);
bool destroy_gateway(std::string name, std::string gateway,
                     std::string netmask);
bool destroy_mobile_interface(std::string name, uint16_t id,
                              std::string ipaddr);
bool destroy_tap(std::string name);
bool destroy_wireless_interface(std::string name, bool use_ipv4, bool use_ipv6);
bool ebtables_broute(std::string name, bool use_ipv4, bool add);
bool ebtables_filter(std::string name, bool use_ipv4, bool add);
bool iptable_config(std::string network, bool add);
bool link_tap_to_bridge(std::string tap_name, std::string bridge_name);
bool setup_gateway(std::string name, std::string ipaddr);
bool shutdown_iface(std::string name);
bool start_dnsmasq(std::string bridge_name, std::string gateway,
                   std::string dhcp_range);
bool stop_dnsmasq(std::string name);
int run_external_command(std::string command);
std::optional<std::string> getUserName(uid_t uid);
void cleanup_gateway(std::string name, std::string ipaddr, bool has_gateway,
                     bool has_dnsmasq, bool has_iptable);

void cleanup_wireless_interface(std::string name, std::string ipaddr,
                                bool has_tap, bool has_ipv4, bool has_ipv6,
                                bool has_gateway);

}  // namespace cuttlefish
