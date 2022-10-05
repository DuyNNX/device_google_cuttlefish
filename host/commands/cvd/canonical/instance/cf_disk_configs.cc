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

#include "cf_disk_configs.h"
#include "cf_configs_common.h"
#include "cf_configs_constants.h"
namespace cuttlefish {
std::map<std::string, Json::ValueType> dataImagKeyMap = {
    {"data_policy", Json::ValueType::stringValue},
    {"userdata_format", Json::ValueType::stringValue},
    {"blank_data_image_mb", Json::ValueType::intValue}};

std::map<std::string, Json::ValueType> diskConfigsKeyMap = {
    {"blank_metadata_image_mb", Json::ValueType::intValue},
    {"blank_sdcard_image_mb", Json::ValueType::intValue},
    {"boot_image", Json::ValueType::stringValue},
    {"data_image", Json::ValueType::stringValue},
    {"init_boot_image", Json::ValueType::stringValue},
    {"metadata_image", Json::ValueType::stringValue},
    {"misc_image", Json::ValueType::stringValue},
    {"otheros_esp_image", Json::ValueType::stringValue},
    {"otheros_initramfs_path", Json::ValueType::stringValue},
    {"otheros_kernel_path", Json::ValueType::stringValue},
    {"otheros_root_image", Json::ValueType::stringValue},
    {"super_image", Json::ValueType::stringValue},
    {"vbmeta_image", Json::ValueType::stringValue},
    {"vbmeta_system_image", Json::ValueType::stringValue},
    {"vendor_boot_image", Json::ValueType::stringValue},
    {"data_image_params", Json::ValueType::objectValue}};

void InitDefaultsDataImageConfigs(
    DataImageConfigs<std::string, int, bool>& configs);
void InitDefaultsDataImageConfigs(
    DataImageConfigs<std::string, int, bool>& configs) {
  configs.data_policy = CF_DEFAULTS_DATA_POLICY;
  configs.userdata_format = CF_DEFAULTS_USERDATA_FORMAT;
  configs.blank_data_image_mb = CF_DEFAULTS_BLANK_DATA_IMAGE_MB;
}
void InitDefaultsDiskConfigs(DiskConfigs<std::string, int, bool>& configs) {
  configs.blank_metadata_image_mb = CF_DEFAULTS_BLANK_METADATA_IMAGE_MB_INT;
  configs.blank_sdcard_image_mb = CF_DEFAULTS_BLANK_SDCARD_IMAGE_MB_INT;
  configs.boot_image = CF_DEFAULTS_BOOT_IMAGE;
  configs.data_image = CF_DEFAULTS_DATA_IMAGE;
  configs.init_boot_image = CF_DEFAULTS_INIT_BOOT_IMAGE;
  configs.metadata_image = CF_DEFAULTS_METADATA_IMAGE;
  configs.misc_image = CF_DEFAULTS_MISC_IMAGE;
  configs.otheros_esp_image = CF_DEFAULTS_OTHEROS_ESP_IMAGE;
  configs.otheros_initramfs_path = CF_DEFAULTS_OTHEROS_INITRAMFS_PATH;
  configs.otheros_kernel_path = CF_DEFAULTS_OTHEROS_KERNEL_PATH;
  configs.otheros_root_image = CF_DEFAULTS_OTHEROS_ROOT_IMAGE;
  configs.super_image = CF_DEFAULTS_SUPER_IMAGE;
  configs.vbmeta_image = CF_DEFAULTS_VBMETA_IMAGE;
  configs.vbmeta_system_image = CF_DEFAULTS_VBMETA_SYSTEM_IMAGE;
  configs.vendor_boot_image = CF_DEFAULTS_VENDOR_BOOT_IMAGE;
  InitDefaultsDataImageConfigs(configs.data_image_params);
}

bool ValidateJsonDiskConfigs(const Json::Value& root) {
  if (!validateTypo(root, diskConfigsKeyMap)) {
    return false;
  }
  if (root.isMember("data_image_params") &&
      !validateTypo(root["data_image_params"], dataImagKeyMap)) {
    return false;
  }

  return true;
}
bool ParseDiskConfigs(const Json::Value& root,
                      DiskConfigs<std::string, int, bool>& configs) {
  return true;
}
bool ValidateDiskConfigs(const DiskConfigs<std::string, int, bool>& configs) {
  return true;
}
}  // namespace cuttlefish