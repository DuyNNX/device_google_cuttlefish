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

struct WifiConfigs {
  std::string ap_kernel_image;
  std::string ap_rootfs_image;
  bool vhost_net;
  std::string vhost_user_mac80211_hwsim;
  std::string wmediumd_config;
};

struct BluetoothConfigs {
  std::string controller_properties_file;
  std::string default_commands_file;
  bool rootcanal_attach_mode;
  bool enable_host;
};

struct ModemSimulatorConfigs {
  bool enable;
  int sim_type;
  int count;
};

struct ConnectivityConfigs {
  std::string ril_dns;
  bool netsim;
  bool netsim_bt;
  WifiConfigs wifi;
  BluetoothConfigs bluetooth;
  ModemSimulatorConfigs modem_simulator;
};

bool ValidateJsonConnectivityConfigs(const Json::Value& root);

void InitDefaultsConnectivityConfigs(ConnectivityConfigs& configs);

bool ParseConnectivityConfigs(const Json::Value& root,
                              ConnectivityConfigs& configs);

bool ValidateConnectivityConfigs(const ConnectivityConfigs& configs);

};  // namespace cuttlefish
