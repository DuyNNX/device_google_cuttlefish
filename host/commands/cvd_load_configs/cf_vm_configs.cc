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
#include "cf_vm_configs.h"
#include "cf_configs_common.h"
namespace cuttlefish {
/***********private functions declarations*************/
void InitDefaultsCrosvmConfigs(CrosvmConfigs<std::string, int, bool>& configs);
void InitDefaultsQemuConfigs(QemuConfigs<std::string, int, bool>& configs);
void InitDefaultsGem5Configs(Gem5Configs<std::string, int, bool>& configs);

bool ValidateCrosvmConfigs(CrosvmConfigs<std::string, int, bool>& configs);
bool ValidateQemuConfigs(QemuConfigs<std::string, int, bool>& configs);
bool ValidateGem5Configs(Gem5Configs<std::string, int, bool>& configs);

bool ParseCrosvmConfigs(const Json::Value& root,
                        CrosvmConfigs<std::string, int, bool>& configs);
bool ParseQemuConfigs(const Json::Value& root,
                      QemuConfigs<std::string, int, bool>& configs);
bool ParseGem5Configs(const Json::Value& root,
                      Gem5Configs<std::string, int, bool>& configs);

std::map<std::string, Json::ValueType> crosvmKeyMap = {
    {"crosvm_binary", Json::ValueType::stringValue},
    {"seccomp_policy_dir", Json::ValueType::stringValue},
    {"enable_sandbox", Json::ValueType::booleanValue},
};

std::map<std::string, Json::ValueType> qemuKeyMap = {
    {"qemu_binary_dir", Json::ValueType::stringValue},
};

std::map<std::string, Json::ValueType> gem5KeyMap = {
    {"gem5_binary_dir", Json::ValueType::stringValue},
    {"gem5_checkpoint_dir", Json::ValueType::stringValue},
    {"gem5_debug_file", Json::ValueType::stringValue},
    {"gem5_debug_flags", Json::ValueType::stringValue},
};

std::map<std::string, Json::ValueType> vmKeyMap = {
    {"cpus", Json::ValueType::intValue},
    {"resume", Json::ValueType::booleanValue},
    {"daemon", Json::ValueType::booleanValue},
    {"vm_manager", Json::ValueType::stringValue},
    {"vsock_guest_cid", Json::ValueType::intValue},
    {"enable_minimal_mode", Json::ValueType::booleanValue},
    {"restart_subprocesses", Json::ValueType::booleanValue},
    {"setupwizard_mode", Json::ValueType::stringValue},
    {"smt", Json::ValueType::booleanValue},
    {"use_allocd", Json::ValueType::booleanValue},
    {"use_sdcard", Json::ValueType::booleanValue},
    {"uuid", Json::ValueType::stringValue},
    {"file_verbosity", Json::ValueType::stringValue},
    {"verbosity", Json::ValueType::stringValue},
    {"run_file_discovery", Json::ValueType::booleanValue},
    {"flagfile", Json::ValueType::stringValue},
    {"fromenv", Json::ValueType::stringValue},
    {"tryfromenv", Json::ValueType::stringValue},
    {"undefok", Json::ValueType::stringValue},
    {"tab_completion_columns", Json::ValueType::intValue},
    {"tab_completion_word", Json::ValueType::stringValue},
    {"config", Json::ValueType::stringValue},
    {"memory_mb", Json::ValueType::intValue},
    {"custom_action_config", Json::ValueType::stringValue},
    {"custom_actions", Json::ValueType::stringValue},
    {"crosvm", Json::ValueType::objectValue},
    {"qemu", Json::ValueType::objectValue},
    {"gem5", Json::ValueType::objectValue}};

bool ValidateJsonVmConfigs(const Json::Value& root) {
  if (!validateTypo(root, vmKeyMap)) {
    return false;
  }
  if (root.isMember("crosvm") && !validateTypo(root["crosvm"], crosvmKeyMap)) {
    return false;
  }
  if (root.isMember("qemu") && !validateTypo(root["qemu"], qemuKeyMap)) {
    return false;
  }
  if (root.isMember("gem5") && !validateTypo(root["gem5"], gem5KeyMap)) {
    return false;
  }

  return true;
}

/**********public functions definitions***********/
bool ParseVmConfigs(const Json::Value& root,
                    VmConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_INT(configs, root, cpus);
  JSON_PARSE_BOOL(configs, root, resume);
  JSON_PARSE_BOOL(configs, root, daemon);
  JSON_PARSE_STRING(configs, root, vm_manager);
  JSON_PARSE_INT(configs, root, vsock_guest_cid);
  JSON_PARSE_BOOL(configs, root, enable_minimal_mode);
  JSON_PARSE_BOOL(configs, root, restart_subprocesses);
  JSON_PARSE_STRING(configs, root, setupwizard_mode);
  JSON_PARSE_BOOL(configs, root, smt);
  JSON_PARSE_BOOL(configs, root, use_allocd);
  JSON_PARSE_BOOL(configs, root, use_sdcard);
  JSON_PARSE_STRING(configs, root, uuid);
  JSON_PARSE_STRING(configs, root, file_verbosity);
  JSON_PARSE_STRING(configs, root, verbosity);
  JSON_PARSE_BOOL(configs, root, run_file_discovery);
  JSON_PARSE_STRING(configs, root, flagfile);
  JSON_PARSE_STRING(configs, root, fromenv);
  JSON_PARSE_STRING(configs, root, tryfromenv);
  JSON_PARSE_STRING(configs, root, undefok);
  JSON_PARSE_INT(configs, root, tab_completion_columns);
  JSON_PARSE_STRING(configs, root, tab_completion_word);
  JSON_PARSE_STRING(configs, root, config);
  JSON_PARSE_INT(configs, root, memory_mb);
  JSON_PARSE_STRING(configs, root, custom_action_config);
  JSON_PARSE_STRING(configs, root, custom_actions);

  if (root.isMember("crosvm")) {
    ParseCrosvmConfigs(root["crosvm"], configs.crosvm);
  }

  if (root.isMember("qemu")) {
    ParseQemuConfigs(root["qemu"], configs.qemu);
  }

  if (root.isMember("gem5")) {
    ParseGem5Configs(root["gem5"], configs.gem5);
  }

  return true;
}
void InitDefaultsVmConfigs(VmConfigs<std::string, int, bool>& configs) {
  configs.cpus = 2;
  configs.resume = true;
  configs.daemon = false;
  configs.vm_manager = "";
  configs.vsock_guest_cid = 3;
  configs.enable_minimal_mode = false;
  configs.restart_subprocesses = true;
  configs.setupwizard_mode = "DISABLED";
  configs.smt = false;
  configs.use_allocd = false;
  configs.use_sdcard = true;
  configs.uuid = "699acfc4-c8c4-11e7-882b-5065f31dc101";
  configs.file_verbosity = "DEBUG";
  configs.verbosity = "INFO";
  configs.run_file_discovery = true;
  configs.flagfile = "";
  configs.fromenv = "";
  configs.tryfromenv = "";
  configs.undefok = "";
  configs.tab_completion_columns = 80;
  configs.tab_completion_word = "";
  configs.config = "phone";
  configs.memory_mb = 2048;
  configs.custom_action_config = "";
  configs.custom_actions = "";
  InitDefaultsCrosvmConfigs(configs.crosvm);
  InitDefaultsQemuConfigs(configs.qemu);
  InitDefaultsGem5Configs(configs.gem5);
}
bool ValidateVmConfigs(const VmConfigs<std::string, int, bool>& configs) {
  // if(!ValidateCrosvmConfigs(configs.crosvm)) return false;
  // ValidateQemuConfigs(configs.qemu);
  // ValidateGem5Configs(configs.gem5);
  return true;
}

/***********private functions*************/
bool ValidateCrosvmConfigs(CrosvmConfigs<std::string, int, bool>& configs) {
  return true;
}
bool ValidateQemuConfigs(QemuConfigs<std::string, int, bool>& configs) {
  return true;
}
bool ValidateGem5Configs(Gem5Configs<std::string, int, bool>& configs) {
  return true;
}

bool ParseCrosvmConfigs(const Json::Value& root,
                        CrosvmConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, crosvm_binary);
  JSON_PARSE_STRING(configs, root, seccomp_policy_dir);
  JSON_PARSE_BOOL(configs, root, enable_sandbox);
  return true;
}

// TODO: implement these getters
std::string GetCrosvmBinary() {
  return "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
         "linux-x86/bin/crosvm";
}
std::string GetSeccompPolicyDir() {
  return "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
         "linux-x86/usr/share/crosvm/x86_64-linux-gnu/seccomp";
}

void InitDefaultsCrosvmConfigs(CrosvmConfigs<std::string, int, bool>& configs) {
  configs.crosvm_binary = GetCrosvmBinary();
  configs.seccomp_policy_dir = GetSeccompPolicyDir();
  configs.enable_sandbox = false;
}

bool ParseQemuConfigs(const Json::Value& root,
                      QemuConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, qemu_binary_dir);
  return true;
}
void InitDefaultsQemuConfigs(QemuConfigs<std::string, int, bool>& configs) {
  configs.qemu_binary_dir = "/usr/bin";
}

bool ParseGem5Configs(const Json::Value& root,
                      Gem5Configs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, gem5_binary_dir);
  JSON_PARSE_STRING(configs, root, gem5_checkpoint_dir);
  JSON_PARSE_STRING(configs, root, gem5_debug_file);
  JSON_PARSE_STRING(configs, root, gem5_debug_flags);
  return true;
}

// TODO: implement these getters
std::string GetGem5BinaryDir() {
  return "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
         "linux-x86/bin/gem5";
}

void InitDefaultsGem5Configs(Gem5Configs<std::string, int, bool>& configs) {
  configs.gem5_binary_dir = GetGem5BinaryDir();
  configs.gem5_checkpoint_dir = "";
  configs.gem5_debug_file = "";
  configs.gem5_debug_flags = "";
}
}  // namespace cuttlefish