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
struct SecurityConfigs {
  T_bool guest_enforce_security;
  T_bool use_random_serial;
  T_string serial_number;
  T_string secure_hals;
  T_bool protected_vm;
};
template <typename T_string, typename T_int, typename T_bool>
struct KernelConfigs {
  T_bool enable_kernel_log;
  T_bool kgdb;
  T_int gdb_port;
  T_bool console;
  T_string extra_kernel_cmdline;
  T_string initramfs_path;
  T_string kernel_path;
};
template <typename T_string, typename T_int, typename T_bool>
struct BootConfigs {
  T_string boot_slot;
  T_string bootloader;
  T_bool deprecated_boot_completed;
  T_bool enable_bootanimation;
  T_string extra_bootconfig_args;
  T_bool pause_in_bootloader;
  T_int reboot_notification_fd;
  SecurityConfigs<T_string, T_int, T_bool> security;
  KernelConfigs<T_string, T_int, T_bool> kernel;
};

bool ValidateJsonBootConfigs(const Json::Value& root);
bool ParseBootConfigs(const Json::Value& root,
                      BootConfigs<std::string, int, bool>& configs);
bool ValidateBootConfigs(const BootConfigs<std::string, int, bool>& configs);
void InitDefaultsBootConfigs(BootConfigs<std::string, int, bool>& configs);

};  // namespace cuttlefish
