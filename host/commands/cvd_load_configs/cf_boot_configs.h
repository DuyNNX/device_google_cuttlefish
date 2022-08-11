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

typedef struct _BootConfigs {
  std::string boot_slot = "";
  std::string bootloader = "";
  bool deprecated_boot_completed = false;
  bool enable_bootanimation = true;
  std::string extra_bootconfig_args = "";
  bool pause_in_bootloader = false;
  int reboot_notification_fd = -1;
  typedef struct _security {
    bool guest_enforce_security = true;
    bool use_random_serial = false;
    std::string serial_number = "CUTTLEFISHCVD01";
    std::string secure_hals = "keymint;gatekeeper";
    bool protected_vm = false;
  } security;
  typedef struct _kernel {
    bool enable_kernel_log = true;
    bool kgdb = false;
    int gdb_port = 0;
    bool console = false;
    std::string extra_kernel_cmdline = "";
    std::string initramfs_path = "";
    std::string kernel_path = "";
  } kernel;
} BootConfigs;

bool ValidateJsonBootConfigs(const Json::Value& root);
bool ParseBootConfigs(const Json::Value& root, BootConfigs& configs);
bool ValidateBootConfigs(const BootConfigs& configs);

};  // namespace cuttlefish
