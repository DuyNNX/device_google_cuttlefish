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
  T_string ap_kernel_image;
  T_string ap_rootfs_image;
  T_bool vhost_net;
  T_string vhost_user_mac80211_hwsim;
  T_string wmediumd_config;
};

template <typename T_string, typename T_int, typename T_bool>
struct BluetoothConfigs {
  T_string bluetooth_controller_properties_file;
  T_string bluetooth_default_commands_file;
  T_bool rootcanal_attach_mode;
  T_bool enable_host_bluetooth;
};

template <typename T_string, typename T_int, typename T_bool>
struct ModemSimulatorConfigs {
  T_bool enable_modem_simulator;
  T_int modem_simulator_sim_type;
  T_int modem_simulator_count;
};

template <typename T_string, typename T_int, typename T_bool>
struct ConnectivityConfigs {
  T_string ril_dns;
  T_bool netsim;
  T_bool netsim_bt;
  WifiConfigs<T_string, T_int, T_bool> wifi;
  BluetoothConfigs<T_string, T_int, T_bool> bluetooth;
  ModemSimulatorConfigs<T_string, T_int, T_bool> modem_simulator;
};

bool ValidateJsonConnectivityConfigs(const Json::Value& root);

void InitDefaultsConnectivityConfigs(
    ConnectivityConfigs<std::string, int, bool>& configs);

bool ParseConnectivityConfigs(
    const Json::Value& root,
    ConnectivityConfigs<std::string, int, bool>& configs);

bool ValidateConnectivityConfigs(
    const ConnectivityConfigs<std::string, int, bool>& configs);

};  // namespace cuttlefish
