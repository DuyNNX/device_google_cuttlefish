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

template <typename T_string, typename T_int, typename T_bool>
struct DataImageConfigs {
  T_string data_policy = "use_existing";
  T_string userdata_format = "f2fs";
  T_int blank_data_image_mb = 0;
};

template <typename T_string, typename T_int, typename T_bool>
struct DiskConfigs {
  T_int blank_metadata_image_mb = 16;
  T_int blank_sdcard_image_mb = 2048;
  T_string boot_image = "";
  T_string data_image = "";
  T_string init_boot_image = "";
  T_string metadata_image = "";
  T_string misc_image = "";
  T_string otheros_esp_image = "";
  T_string otheros_initramfs_path = "";
  T_string otheros_kernel_path = "";
  T_string otheros_root_image = "";
  T_string super_image = "";
  T_string vbmeta_image = "";
  T_string vbmeta_system_image = "";
  T_string vendor_boot_image = "";
  DataImageConfigs<T_string, T_int, T_bool> data_image_configs;
};

bool ValidateJsonDiskConfigs(const Json::Value& root);
bool ParseDiskConfigs(const Json::Value& root,
                      DiskConfigs<std::string, int, bool>& configs);
bool ValidateDiskConfigs(const DiskConfigs<std::string, int, bool>& configs);

};  // namespace cuttlefish
