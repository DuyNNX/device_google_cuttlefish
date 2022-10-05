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

struct CrosvmConfigs {
  std::string binary_dir;
  std::string seccomp_policy_dir;
  bool enable_sandbox;
};

struct QemuConfigs {
  std::string binary_dir;
};

struct Gem5Configs {
  std::string binary_dir;
  std::string checkpoint_dir;
  std::string debug_file;
  std::string debug_flags;
};

struct VmConfigs {
  int cpus;
  bool resume;
  bool daemon;
  std::string vm_manager;
  int vsock_guest_cid;
  bool enable_minimal_mode;
  bool restart_subprocesses;
  std::string setupwizard_mode;
  bool smt;
  bool use_allocd;
  bool use_sdcard;
  std::string uuid;
  std::string file_verbosity;
  std::string verbosity;
  bool run_file_discovery;
  std::string config;
  int memory_mb;
  std::string custom_action_config;
  std::string custom_actions;
  // Only one vm manager configs should be passed
  CrosvmConfigs crosvm;
  QemuConfigs qemu;
  Gem5Configs gem5;
};

bool ValidateJsonVmConfigs(const Json::Value& root);
void InitDefaultsVmConfigs(VmConfigs& configs);
bool ParseVmConfigs(const Json::Value& root, VmConfigs& configs);
bool ValidateVmConfigs(const VmConfigs& configs);
};  // namespace cuttlefish
