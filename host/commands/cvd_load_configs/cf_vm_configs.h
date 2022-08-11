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
struct CrosvmConfigs {
  T_string crosvm_binary;
  T_string seccomp_policy_dir;
  T_bool enable_sandbox;
};

template <typename T_string, typename T_int, typename T_bool>
struct QemuConfigs {
  T_string qemu_binary_dir;
};

template <typename T_string, typename T_int, typename T_bool>
struct Gem5Configs {
  T_string gem5_binary_dir;
  T_string gem5_checkpoint_dir;
  T_string gem5_debug_file;
  T_string gem5_debug_flags;
};

template <typename T_string, typename T_int, typename T_bool>
struct VmConfigs {
  T_int cpus;
  T_bool resume;
  T_bool daemon;
  T_string vm_manager;
  T_int vsock_guest_cid;
  T_bool enable_minimal_mode;
  T_bool restart_subprocesses;
  T_string setupwizard_mode;
  T_bool smt;
  T_bool use_allocd;
  T_bool use_sdcard;
  T_string uuid;
  T_string file_verbosity;
  T_string verbosity;
  T_bool run_file_discovery;
  T_string flagfile;
  T_string fromenv;
  T_string tryfromenv;
  T_string undefok;
  T_int tab_completion_columns;
  T_string tab_completion_word;
  T_string config;
  T_int memory_mb;
  T_string custom_action_config;
  T_string custom_actions;
  // Only one vm manager configs should be passed
  CrosvmConfigs<T_string, T_int, T_bool> crosvmManager;
  QemuConfigs<T_string, T_int, T_bool> qemuManager;
  Gem5Configs<T_string, T_int, T_bool> gem5Manager;
};

bool ValidateJsonVmConfigs(const Json::Value& root);
bool ParseVmConfigs(const Json::Value& root,
                    VmConfigs<std::string, int, bool>& configs);
bool ValidateVmConfigs(const VmConfigs<std::string, int, bool>& configs);
void InitDefaultsVmConfigs(VmConfigs<std::string, int, bool>& configs);
};  // namespace cuttlefish
