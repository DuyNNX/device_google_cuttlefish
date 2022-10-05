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
#include "cf_configs_constants.h"
#include "host/frontend/webrtc/lib/utils.h"
#include "host/libs/config/cuttlefish_config.h"
namespace cuttlefish {
/***********private functions declarations*************/
void InitDefaultsCrosvmConfigs(CrosvmConfigs<std::string, int, bool>& configs);
void InitDefaultsQemuConfigs(QemuConfigs<std::string, int, bool>& configs);
void InitDefaultsGem5Configs(Gem5Configs<std::string, int, bool>& configs);

bool ParseCrosvmConfigs(const Json::Value& root,
                        CrosvmConfigs<std::string, int, bool>& configs);
bool ParseQemuConfigs(const Json::Value& root,
                      QemuConfigs<std::string, int, bool>& configs);
bool ParseGem5Configs(const Json::Value& root,
                      Gem5Configs<std::string, int, bool>& configs);

std::map<std::string, Json::ValueType> crosvmKeyMap = {
    {"binary_dir", Json::ValueType::stringValue},
    {"seccomp_policy_dir", Json::ValueType::stringValue},
    {"enable_sandbox", Json::ValueType::booleanValue},
};

std::map<std::string, Json::ValueType> qemuKeyMap = {
    {"binary_dir", Json::ValueType::stringValue},
};

std::map<std::string, Json::ValueType> gem5KeyMap = {
    {"binary_dir", Json::ValueType::stringValue},
    {"checkpoint_dir", Json::ValueType::stringValue},
    {"debug_file", Json::ValueType::stringValue},
    {"debug_flags", Json::ValueType::stringValue},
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
  configs.cpus = CF_DEFAULTS_CPUS;
  configs.resume = CF_DEFAULTS_RESUME;
  configs.daemon = CF_DEFAULTS_DAEMON;
  configs.vm_manager = CF_DEFAULTS_VM_MANAGER;
  configs.vsock_guest_cid = CF_DEFAULTS_VSOCK_GUEST_CID;
  configs.enable_minimal_mode = CF_DEFAULTS_ENABLE_MINIMAL_MODE;
  configs.restart_subprocesses = CF_DEFAULTS_RESTART_SUBPROCESSES;
  configs.setupwizard_mode = CF_DEFAULTS_SETUPWIZARD_MODE;
  configs.smt = CF_DEFAULTS_SMT;
  configs.use_allocd = CF_DEFAULTS_USE_ALLOCD;
  configs.use_sdcard = CF_DEFAULTS_USE_SDCARD;
  configs.uuid = CF_DEFAULTS_UUID;
  configs.file_verbosity = CF_DEFAULTS_FILE_VERBOSITY;
  configs.verbosity = CF_DEFAULTS_VERBOSITY;
  configs.run_file_discovery = CF_DEFAULTS_RUN_FILE_DISCOVERY;
  configs.config = CF_DEFAULTS_CONFIG;
  configs.memory_mb = CF_DEFAULTS_MEMORY_MB;
  configs.custom_action_config = CF_DEFAULTS_CUSTOM_ACTION_CONFIG;
  configs.custom_actions = CF_DEFAULTS_CUSTOM_ACTIONS;
  InitDefaultsCrosvmConfigs(configs.crosvm);
  InitDefaultsQemuConfigs(configs.qemu);
  InitDefaultsGem5Configs(configs.gem5);
}
bool ValidateVmConfigs(const VmConfigs<std::string, int, bool>& configs) {
  return true;
}
/***********private functions*************/
bool ParseCrosvmConfigs(const Json::Value& root,
                        CrosvmConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, binary_dir);
  JSON_PARSE_STRING(configs, root, seccomp_policy_dir);
  JSON_PARSE_BOOL(configs, root, enable_sandbox);
  return true;
}

std::string GetSeccompPolicyDir() {
  static const std::string kSeccompDir = std::string("usr/share/crosvm/") +
                                         cuttlefish::HostArchStr() +
                                         "-linux-gnu/seccomp";
  return DefaultHostArtifactsPath(kSeccompDir);
}

void InitDefaultsCrosvmConfigs(CrosvmConfigs<std::string, int, bool>& configs) {
  configs.binary_dir = CF_DEFAULTS_CROSVM_BINARY;
  configs.seccomp_policy_dir = CF_DEFAULTS_SECCOMP_POLICY_DIR;
  configs.enable_sandbox = CF_DEFAULTS_ENABLE_SANDBOX;
}

bool ParseQemuConfigs(const Json::Value& root,
                      QemuConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, binary_dir);
  return true;
}
void InitDefaultsQemuConfigs(QemuConfigs<std::string, int, bool>& configs) {
  configs.binary_dir = CF_DEFAULTS_QEMU_BINARY_DIR;
}

bool ParseGem5Configs(const Json::Value& root,
                      Gem5Configs<std::string, int, bool>& configs) {
  JSON_PARSE_STRING(configs, root, binary_dir);
  JSON_PARSE_STRING(configs, root, checkpoint_dir);
  JSON_PARSE_STRING(configs, root, debug_file);
  JSON_PARSE_STRING(configs, root, debug_flags);
  return true;
}

void InitDefaultsGem5Configs(Gem5Configs<std::string, int, bool>& configs) {
  configs.binary_dir = CF_DEFAULTS_GEM5_BINARY_DIR;
  configs.checkpoint_dir = CF_DEFAULTS_GEM5_CHECKPOINT_DIR;
  configs.debug_file = CF_DEFAULTS_GEM5_DEBUG_FILE;
  configs.debug_flags = CF_DEFAULTS_GEM5_DEBUG_FLAGS;
}
}  // namespace cuttlefish