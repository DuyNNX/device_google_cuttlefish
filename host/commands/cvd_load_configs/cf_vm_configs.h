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

typedef struct _VmConfigs {
  int cpus = 2;
  bool resume = true;
  bool daemon = false;
  std::string vm_manager = "";
  int vsock_guest_cid = 3;
  bool enable_minimal_mode = false;
  bool restart_subprocesses = true;
  std::string setupwizard_mode = "DISABLED";
  bool smt = false;
  bool use_allocd = false;
  bool use_sdcard = true;
  std::string uuid = "699acfc4-c8c4-11e7-882b-5065f31dc101";
  std::string file_verbosity = "DEBUG";
  std::string verbosity = "INFO";
  bool run_file_discovery = true;
  std::string flagfile = "";
  std::string fromenv = "";
  std::string tryfromenv = "";
  std::string undefok = "";
  int tab_completion_columns = 80;
  std::string tab_completion_word = "";
  std::string config = "phone";
  int memory_mb = 2048;
  std::string custom_action_config = "";
  std::string custom_actions = "";
  typedef struct _VmManagerCrosvm {
    std::string crosvm_binary =
        "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
        "linux-x86/bin/crosvm";
    std::string seccomp_policy_dir =
        "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
        "linux-x86/usr/share/crosvm/x86_64-linux-gnu/seccomp";
    bool enable_sandbox = false;
  } VmManagerCrosvm;
  typedef struct _VmManagerQemu {
    std::string qemu_binary_dir = "/usr/bin";
  } VmManagerQemu;
  typedef struct _VmManagerGem5 {
    std::string gem5_binary_dir =
        "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
        "linux-x86/bin/gem5";
    std::string gem5_checkpoint_dir = "";
    std::string gem5_debug_file = "";
    std::string gem5_debug_flags = "";
  } VmManagerGem5;

  union VmManager {
    VmManagerCrosvm vm_manager_crosvm;
    VmManagerQemu vm_manager_qemu;
    VmManagerGem5 vm_manager_gem5;
  };
} VmConfigs;

bool ValidateJsonVmConfigs(const Json::Value& root);
bool ParseVmConfigs(const Json::Value& root, VmConfigs& configs);
bool ValidateVmConfigs(const VmConfigs& configs);

};  // namespace cuttlefish
