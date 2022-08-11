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

namespace cuttlefish {

bool ParseSecurityConfigs(const Json::Value& root,
                          SecurityConfigs<std::string, int, bool>& configs);
bool ParseKernelConfigs(const Json::Value& root,
                        KernelConfigs<std::string, int, bool>& configs);

bool ValidateJsonBootConfigs(const Json::Value& root) { return true; }
bool ParseBootConfigs(const Json::Value& root,
                      BootConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, boot_slot);
  JSON_PARSE_STRING(configs, root, bootloader);
  JSON_PARSE_BOOL(configs, root, deprecated_boot_completed);
  JSON_PARSE_BOOL(configs, root, enable_bootanimation);
  JSON_PARSE_STRING(configs, root, extra_bootconfig_args);
  JSON_PARSE_BOOL(configs, root, pause_in_bootloader);
  JSON_PARSE_INT(configs, root, reboot_notification_fd);
  // TODO: Fix rhe root of sub-tree
  ParseSecurityConfigs(root, configs.security);
  ParseKernelConfigs(root, configs.kernel);
  return true;
}
bool ValidateBootConfigs(const BootConfigs<std::string, int, bool>& configs) {
  return true;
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
}  // namespace cuttlefish