/*
 * Copyright (C) 2022 The Android Open Source Project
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
#include "cf_connectivity_configs.h"
#include "cf_configs_common.h"

namespace cuttlefish {
bool ParseWifiConfigs(const Json::Value& root,
                      WifiConfigs<std::string, int, bool>& configs);
bool ParseBluetoothConfigs(const Json::Value& root,
                           BluetoothConfigs<std::string, int, bool>& configs);
bool ParseModemSimulatorConfigs(
    const Json::Value& root,
    ModemSimulatorConfigs<std::string, int, bool>& configs);

bool ValidateJsonConnectivityConfigs(const Json::Value& root) { return true; }
bool ParseConnectivityConfigs(
    const Json::Value& root,
    ConnectivityConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, ril_dns);
  JSON_PARSE_BOOL(configs, root, netsim);
  JSON_PARSE_BOOL(configs, root, netsim_bt);
  ParseWifiConfigs(root, configs.wifi);
  ParseBluetoothConfigs(root, configs.bluetooth);
  ParseModemSimulatorConfigs(root, configs.modem_simulator);
  return true;
}
bool ValidateConnectivityConfigs(
    const ConnectivityConfigs<std::string, int, bool>& configs) {
  return true;
}

/************ Private functions**************/
bool ParseWifiConfigs(const Json::Value& root,
                      WifiConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, ap_kernel_image);
  JSON_PARSE_STRING(configs, root, ap_rootfs_image);
  JSON_PARSE_BOOL(configs, root, vhost_net);
  JSON_PARSE_STRING(configs, root, vhost_user_mac80211_hwsim);
  JSON_PARSE_STRING(configs, root, wmediumd_config);
  return true;
}
bool ParseBluetoothConfigs(const Json::Value& root,
                           BluetoothConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, bluetooth_controller_properties_file);
  JSON_PARSE_STRING(configs, root, bluetooth_default_commands_file);
  JSON_PARSE_BOOL(configs, root, rootcanal_attach_mode);
  JSON_PARSE_BOOL(configs, root, enable_host_bluetooth);
  return true;
}
bool ParseModemSimulatorConfigs(
    const Json::Value& root,
    ModemSimulatorConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_BOOL(configs, root, enable_modem_simulator);
  JSON_PARSE_INT(configs, root, modem_simulator_sim_type);
  JSON_PARSE_INT(configs, root, modem_simulator_count);
  return true;
}
}  // namespace cuttlefish