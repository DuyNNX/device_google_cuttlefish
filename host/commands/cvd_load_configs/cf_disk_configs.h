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
typedef struct _DiskConfigs {
  int blank_metadata_image_mb = 16;
  int blank_sdcard_image_mb = 2048;
  std::string boot_image = "";
  std::string data_image = "";
  std::string init_boot_image = "";
  std::string metadata_image = "";
  std::string misc_image = "";
  std::string otheros_esp_image = "";
  std::string otheros_initramfs_path = "";
  std::string otheros_kernel_path = "";
  std::string otheros_root_image = "";
  std::string super_image = "";
  std::string vbmeta_image = "";
  std::string vbmeta_system_image = "";
  std::string vendor_boot_image = "";
  typedef struct _data_image_configs {
    std::string data_policy = "use_existing";
    std::string userdata_format = "f2fs";
    int blank_data_image_mb = 0;
  } data_image_configs;
} DiskConfigs;

bool ValidateJsonDiskConfigs(const Json::Value& root);
bool ParseDiskConfigs(const Json::Value& root, DiskConfigs& configs);
bool ValidateDiskConfigs(const DiskConfigs& configs);

};  // namespace cuttlefish
