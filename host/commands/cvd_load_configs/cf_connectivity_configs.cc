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
#include "cf_configs_constants.h"

namespace cuttlefish {
std::map<std::string, Json::ValueType> wifiKeyMap = {
    {"ap_kernel_image", Json::ValueType::stringValue},
    {"ap_rootfs_image", Json::ValueType::stringValue},
    {"vhost_net", Json::ValueType::booleanValue},
    {"vhost_user_mac80211_hwsim", Json::ValueType::stringValue},
    {"wmediumd_config", Json::ValueType::stringValue},
};

std::map<std::string, Json::ValueType> bluetoothKeyMap = {
    {"bluetooth_controller_properties_file", Json::ValueType::stringValue},
    {"bluetooth_default_commands_file", Json::ValueType::stringValue},
    {"rootcanal_attach_mode", Json::ValueType::booleanValue},
    {"enable_host_bluetooth", Json::ValueType::booleanValue}};

std::map<std::string, Json::ValueType> modemSimulatorKeyMap = {
    {"enable_modem_simulator", Json::ValueType::booleanValue},
    {"modem_simulator_sim_type", Json::ValueType::intValue},
    {"modem_simulator_count", Json::ValueType::intValue},
};

std::map<std::string, Json::ValueType> connectivityKeyMap = {
    {"ril_dns", Json::ValueType::stringValue},
    {"netsim", Json::ValueType::booleanValue},
    {"netsim_bt", Json::ValueType::booleanValue},
    {"wifi", Json::ValueType::objectValue},
    {"bluetooth", Json::ValueType::objectValue},
    {"modem_simulator", Json::ValueType::objectValue}};

bool ParseWifiConfigs(const Json::Value& root,
                      WifiConfigs<std::string, int, bool>& configs);
bool ParseBluetoothConfigs(const Json::Value& root,
                           BluetoothConfigs<std::string, int, bool>& configs);
bool ParseModemSimulatorConfigs(
    const Json::Value& root,
    ModemSimulatorConfigs<std::string, int, bool>& configs);

void InitDefaultsWifiConfigs(WifiConfigs<std::string, int, bool>& configs);
void InitDefaultsBluetoothConfigs(
    BluetoothConfigs<std::string, int, bool>& configs);
void InitDefaultsModemSimulatorConfigs(
    ModemSimulatorConfigs<std::string, int, bool>& configs);

bool ValidateJsonConnectivityConfigs(const Json::Value& root) {
  if (!validateTypo(root, connectivityKeyMap)) return false;
  if (root.isMember("wifi") && !validateTypo(root["wifi"], wifiKeyMap)) {
    return false;
  }
  if (root.isMember("bluetooth") &&
      !validateTypo(root["bluetooth"], bluetoothKeyMap)) {
    return false;
  }
  if (root.isMember("modem_simulator") &&
      !validateTypo(root["modem_simulator"], modemSimulatorKeyMap)) {
    return false;
  }

  return true;
}
bool ParseConnectivityConfigs(
    const Json::Value& root,
    ConnectivityConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, ril_dns);
  JSON_PARSE_BOOL(configs, root, netsim);
  JSON_PARSE_BOOL(configs, root, netsim_bt);
  ParseWifiConfigs(root["wifi"], configs.wifi);
  ParseBluetoothConfigs(root["bluetooth"], configs.bluetooth);
  ParseModemSimulatorConfigs(root["modem_simulator"], configs.modem_simulator);
  return true;
}
bool ValidateConnectivityConfigs(
    const ConnectivityConfigs<std::string, int, bool>& configs) {
  return true;
}
void InitDefaultsConnectivityConfigs(
    ConnectivityConfigs<std::string, int, bool>& configs) {
  configs.ril_dns = CF_CONFIGS_RIL_DNS;
  configs.netsim = CF_CONFIGS_NETSIM;
  configs.netsim_bt = CF_CONFIGS_NETSIM_BT;
  InitDefaultsWifiConfigs(configs.wifi);
  InitDefaultsBluetoothConfigs(configs.bluetooth);
  InitDefaultsModemSimulatorConfigs(configs.modem_simulator);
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

// TODO: Fix these getters later
std::string GetApKernelImage() {
  return "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
         "linux-x86/etc/openwrt/images/kernel_for_openwrt";
}
std::string GetApRootfsImage() {
  return "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
         "linux-x86/etc/openwrt/images/openwrt_rootfs";
}

void InitDefaultsWifiConfigs(WifiConfigs<std::string, int, bool>& configs) {
  configs.ap_kernel_image = GetApKernelImage();
  configs.ap_rootfs_image = GetApRootfsImage();
  configs.vhost_net = CF_CONFIGS_VHOST_NET;
  configs.vhost_user_mac80211_hwsim = CF_CONFIGS_VHOST_USER_MAC80211_HWSIM;
  configs.wmediumd_config = CF_CONFIGS_WMEDIUMD_CONFIG;
}

void InitDefaultsBluetoothConfigs(
    BluetoothConfigs<std::string, int, bool>& configs) {
  configs.bluetooth_controller_properties_file =
      CF_CONFIGS_BLUETOOTH_CONTROLLER_PROPERTIES_FILE;
  configs.bluetooth_default_commands_file =
      CF_CONFIGS_BLUETOOTH_DEFAULT_COMMANDS_FILE;
  configs.rootcanal_attach_mode = CF_CONFIGS_ROOTCANAL_ATTACH_MODE;
  configs.enable_host_bluetooth = CF_CONFIGS_ENABLE_HOST_BLUETOOTH;
}

void InitDefaultsModemSimulatorConfigs(
    ModemSimulatorConfigs<std::string, int, bool>& configs) {
  configs.enable_modem_simulator = CF_CONFIGS_ENABLE_MODEM_SIMULATOR;
  configs.modem_simulator_sim_type = CF_CONFIGS_MODEM_SIMULATOR_SIM_TYPE;
  configs.modem_simulator_count = CF_CONFIGS_MODEM_SIMULATOR_COUNT;
}

}  // namespace cuttlefish