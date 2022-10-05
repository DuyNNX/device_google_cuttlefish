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

struct SecurityConfigs {
  bool guest_enforce_security;
  bool use_random_serial;
  std::string serial_number;
  std::string secure_hals;
  bool protected_vm;
};

struct KernelConfigs {
  bool enable_kernel_log;
  bool kgdb;
  int gdb_port;
  bool console;
  std::string extra_kernel_cmdline;
  std::string initramfs_path;
  std::string kernel_path;
};

struct BootConfigs {
  std::string boot_slot;
  std::string bootloader;
  bool deprecated_boot_completed;
  bool enable_bootanimation;
  std::string extra_bootconfig_args;
  bool pause_in_bootloader;
  int reboot_notification_fd;
  SecurityConfigs security;
  KernelConfigs kernel;
};

bool ValidateJsonBootConfigs(const Json::Value& root);
void InitDefaultsBootConfigs(BootConfigs& configs);
bool ParseBootConfigs(const Json::Value& root, BootConfigs& configs);
bool ValidateBootConfigs(const BootConfigs& configs);

};  // namespace cuttlefish
