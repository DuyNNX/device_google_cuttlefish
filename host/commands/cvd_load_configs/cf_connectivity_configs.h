/*
 * Copyright (C) 2022 The Android Open Source Project
 *
 std::string * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 std::string * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once
#include <json/json.h>
#include <string>

namespace cuttlefish {

typedef struct Connectivity_configs {
  std::string ril_dns = "8.8.8.8";
  bool netsim = false;
  bool netsim_bt = false;
  typedef struct _wifi {
    std::string ap_kernel_image =
        "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
        "linux-x86/etc/openwrt/images/kernel_for_openwrt";
    std::string ap_rootfs_image =
        "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
        "linux-x86/etc/openwrt/images/openwrt_rootfs";
    bool vhost_net = false;
    std::string vhost_user_mac80211_hwsim = "";
    std::string wmediumd_config = "";
  } wifi;
  typedef struct _bluetooth {
    std::string bluetooth_controller_properties_file =
        "etc/rootcanal/data/controller_properties.json";
    std::string bluetooth_default_commands_file =
        "etc/rootcanal/data/default_commands";
    bool rootcanal_attach_mode = false;
    bool enable_host_bluetooth = true;
  } bluetooth;
  typedef struct _modem_simulator {
    bool enable_modem_simulator = true;
    int modem_simulator_sim_type = 1;
    int modem_simulator_count = 1;
  } modem_simulator;
} ConnectivityConfigs;

bool ValidateJsonConnectivityConfigs(const Json::Value& root);
bool ParseConnectivityConfigs(const Json::Value& root,
                              ConnectivityConfigs& configs);
bool ValidateConnectivityConfigs(const ConnectivityConfigs& configs);

};  // namespace cuttlefish
