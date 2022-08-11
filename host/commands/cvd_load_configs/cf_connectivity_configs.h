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
template <typename T_string, typename T_int, typename T_bool>
struct WifiConfigs {
  T_string ap_kernel_image =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
      "linux-x86/etc/openwrt/images/kernel_for_openwrt";
  T_string ap_rootfs_image =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
      "linux-x86/etc/openwrt/images/openwrt_rootfs";
  T_bool vhost_net = false;
  T_string vhost_user_mac80211_hwsim = "";
  T_string wmediumd_config = "";
};

template <typename T_string, typename T_int, typename T_bool>
struct BluetoothConfigs {
  T_string bluetooth_controller_properties_file =
      "etc/rootcanal/data/controller_properties.json";
  T_string bluetooth_default_commands_file =
      "etc/rootcanal/data/default_commands";
  T_bool rootcanal_attach_mode = false;
  T_bool enable_host_bluetooth = true;
};

template <typename T_string, typename T_int, typename T_bool>
struct ModemSimulatorConfigs {
  T_bool enable_modem_simulator = true;
  T_int modem_simulator_sim_type = 1;
  T_int modem_simulator_count = 1;
};

template <typename T_string, typename T_int, typename T_bool>
struct ConnectivityConfigs {
  T_string ril_dns = "8.8.8.8";
  T_bool netsim = false;
  T_bool netsim_bt = false;
  WifiConfigs<T_string, T_int, T_bool> wifi;
  BluetoothConfigs<T_string, T_int, T_bool> bluetooth;
  ModemSimulatorConfigs<T_string, T_int, T_bool> modem_simulator;
};

bool ValidateJsonConnectivityConfigs(const Json::Value& root);
bool ParseConnectivityConfigs(
    const Json::Value& root,
    ConnectivityConfigs<std::string, int, bool>& configs);
bool ValidateConnectivityConfigs(
    const ConnectivityConfigs<std::string, int, bool>& configs);

};  // namespace cuttlefish
