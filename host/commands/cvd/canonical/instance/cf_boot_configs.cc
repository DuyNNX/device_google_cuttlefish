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
#include "cf_boot_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"

namespace cuttlefish {
std::map<std::string, Json::ValueType> securitykeyMap = {
    {"guest_enforce_security", Json::ValueType::booleanValue},
    {"use_random_serial", Json::ValueType::booleanValue},
    {"serial_number", Json::ValueType::stringValue},
    {"secure_hals", Json::ValueType::stringValue},
    {"protected_vm", Json::ValueType::booleanValue}};

std::map<std::string, Json::ValueType> kernelkeyMap = {
    {"enable_kernel_log", Json::ValueType::booleanValue},
    {"kgdb", Json::ValueType::booleanValue},
    {"gdb_port", Json::ValueType::intValue},
    {"console", Json::ValueType::booleanValue},
    {"extra_kernel_cmdline", Json::ValueType::stringValue},
    {"initramfs_path", Json::ValueType::stringValue},
    {"kernel_path", Json::ValueType::stringValue},
};

std::map<std::string, Json::ValueType> bootkeyMap = {
    {"boot_slot", Json::ValueType::stringValue},
    {"bootloader", Json::ValueType::stringValue},
    {"deprecated_boot_completed", Json::ValueType::booleanValue},
    {"enable_bootanimation", Json::ValueType::booleanValue},
    {"extra_bootconfig_args", Json::ValueType::stringValue},
    {"pause_in_bootloader", Json::ValueType::booleanValue},
    {"reboot_notification_fd", Json::ValueType::intValue},
    {"security", Json::ValueType::objectValue},
    {"kernel", Json::ValueType::objectValue}};

bool ParseSecurityConfigs(const Json::Value& root,
                          SecurityConfigs<std::string, int, bool>& configs);
bool ParseKernelConfigs(const Json::Value& root,
                        KernelConfigs<std::string, int, bool>& configs);
void InitDefaultsSecurityConfigs(
    SecurityConfigs<std::string, int, bool>& configs);
void InitDefaultsKernelConfigs(KernelConfigs<std::string, int, bool>& configs);

bool ValidateJsonBootConfigs(const Json::Value& root) {
  if (!validateTypo(root, bootkeyMap)) return false;
  if (root.isMember("security") &&
      !validateTypo(root["security"], securitykeyMap)) {
    return false;
  }
  if (root.isMember("kernel") && !validateTypo(root["kernel"], kernelkeyMap)) {
    return false;
  }

  return true;
}
bool ParseBootConfigs(const Json::Value& root,
                      BootConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, boot_slot);
  JSON_PARSE_STRING(configs, root, bootloader);
  JSON_PARSE_BOOL(configs, root, deprecated_boot_completed);
  JSON_PARSE_BOOL(configs, root, enable_bootanimation);
  JSON_PARSE_STRING(configs, root, extra_bootconfig_args);
  JSON_PARSE_BOOL(configs, root, pause_in_bootloader);
  JSON_PARSE_INT(configs, root, reboot_notification_fd);

  if (root.isMember("security")) {
    ParseSecurityConfigs(root["security"], configs.security);
  }

  if (root.isMember("kernel")) {
    ParseKernelConfigs(root["kernel"], configs.kernel);
  }

  return true;
}
bool ValidateBootConfigs(const BootConfigs<std::string, int, bool>& configs) {
  return true;
}

void InitDefaultsBootConfigs(BootConfigs<std::string, int, bool>& configs) {
  configs.boot_slot = CF_DEFAULTS_BOOT_SLOT;
  configs.bootloader = CF_DEFAULTS_BOOTLOADER;
  configs.deprecated_boot_completed = CF_DEFAULTS_DEPRECATED_BOOT_COMPLETED;
  configs.enable_bootanimation = CF_DEFAULTS_ENABLE_BOOTANIMATION;
  configs.extra_bootconfig_args = CF_DEFAULTS_EXTRA_BOOTCONFIG_ARGS;
  configs.pause_in_bootloader = CF_DEFAULTS_PAUSE_IN_BOOTLOADER;
  configs.reboot_notification_fd = CF_DEFAULTS_REBOOT_NOTIFICATION_FD;
  InitDefaultsSecurityConfigs(configs.security);
  InitDefaultsKernelConfigs(configs.kernel);
}
/******** frivate functions *********/
bool ParseSecurityConfigs(const Json::Value& root,
                          SecurityConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_BOOL(configs, root, guest_enforce_security);
  JSON_PARSE_BOOL(configs, root, use_random_serial);
  JSON_PARSE_STRING(configs, root, serial_number);
  JSON_PARSE_STRING(configs, root, secure_hals);
  JSON_PARSE_BOOL(configs, root, protected_vm);
  return true;
}
void InitDefaultsSecurityConfigs(
    SecurityConfigs<std::string, int, bool>& configs) {
  configs.guest_enforce_security = CF_DEFAULTS_GUEST_ENFORCE_SECURITY;
  configs.use_random_serial = CF_DEFAULTS_USE_RANDOM_SERIAL;
  configs.serial_number = CF_DEFAULTS_SERIAL_NUMBER;
  configs.secure_hals = CF_DEFAULTS_SECURE_HALS;
  configs.protected_vm = CF_DEFAULTS_PROTECTED_VM;
}

bool ParseKernelConfigs(const Json::Value& root,
                        KernelConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_BOOL(configs, root, enable_kernel_log);
  JSON_PARSE_BOOL(configs, root, kgdb);
  JSON_PARSE_INT(configs, root, gdb_port);
  JSON_PARSE_BOOL(configs, root, console);
  JSON_PARSE_STRING(configs, root, extra_kernel_cmdline);
  JSON_PARSE_STRING(configs, root, initramfs_path);
  JSON_PARSE_STRING(configs, root, kernel_path);
  return true;
}
void InitDefaultsKernelConfigs(KernelConfigs<std::string, int, bool>& configs) {
  configs.enable_kernel_log = CF_DEFAULTS_ENABLE_KERNEL_LOG;
  configs.kgdb = CF_DEFAULTS_KGDB;
  configs.gdb_port = CF_DEFAULTS_GDB_PORT;
  configs.console = CF_DEFAULTS_CONSOLE;
  configs.extra_kernel_cmdline = CF_DEFAULTS_EXTRA_KERNEL_CMDLINE;
  configs.initramfs_path = CF_DEFAULTS_INITRAMFS_PATH;
  configs.kernel_path = CF_DEFAULTS_KERNEL_PATH;
}
}  // namespace cuttlefish