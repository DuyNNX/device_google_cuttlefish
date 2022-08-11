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
#include <vector>

namespace cuttlefish {

template <typename T_string, typename T_int, typename T_bool>
struct VmManagerCrosvm {
  T_string crosvm_binary =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
      "linux-x86/bin/crosvm";
  T_string seccomp_policy_dir =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
      "linux-x86/usr/share/crosvm/x86_64-linux-gnu/seccomp";
  T_bool enable_sandbox = false;
};

template <typename T_string, typename T_int, typename T_bool>
struct VmManagerQemu {
  T_string qemu_binary_dir = "/usr/bin";
};

template <typename T_string, typename T_int, typename T_bool>
struct VmManagerGem5 {
  T_string gem5_binary_dir =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
      "linux-x86/bin/gem5";
  T_string gem5_checkpoint_dir = "";
  T_string gem5_debug_file = "";
  T_string gem5_debug_flags = "";
};

template <typename T_string, typename T_int, typename T_bool>
struct VmConfigs {
  T_int cpus = 2;
  T_bool resume = true;
  T_bool daemon = false;
  T_string vm_manager = "";
  T_int vsock_guest_cid = 3;
  T_bool enable_minimal_mode = false;
  T_bool restart_subprocesses = true;
  T_string setupwizard_mode = "DISABLED";
  T_bool smt = false;
  T_bool use_allocd = false;
  T_bool use_sdcard = true;
  T_string uuid = "699acfc4-c8c4-11e7-882b-5065f31dc101";
  T_string file_verbosity = "DEBUG";
  T_string verbosity = "INFO";
  T_bool run_file_discovery = true;
  T_string flagfile = "";
  T_string fromenv = "";
  T_string tryfromenv = "";
  T_string undefok = "";
  T_int tab_completion_columns = 80;
  T_string tab_completion_word = "";
  T_string config = "phone";
  T_int memory_mb = 2048;
  T_string custom_action_config = "";
  T_string custom_actions = "";
  union VmManager {
    VmManagerCrosvm<T_string, T_int, T_bool> vm_manager_crosvm;
    VmManagerQemu<T_string, T_int, T_bool> vm_manager_qemu;
    VmManagerGem5<T_string, T_int, T_bool> vm_manager_gem5;
  };
};

bool ValidateJsonVmConfigs(const Json::Value& root);
bool ParseVmConfigs(const Json::Value& root,
                    VmConfigs<std::string, int, bool>& configs);
bool ValidateVmConfigs(const VmConfigs<std::string, int, bool>& configs);

};  // namespace cuttlefish
