//
// Copyright (C) 2020 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "misc_info.h"

#include <set>
#include <string>

#include <android-base/logging.h>
#include <android-base/strings.h>

#include "common/libs/utils/contains.h"
#include "common/libs/utils/result.h"

namespace cuttlefish {
namespace {

constexpr char kDynamicPartitions[] = "dynamic_partition_list";
constexpr char kGoogleDynamicPartitions[] = "google_dynamic_partitions";
constexpr char kSuperBlockDevices[] = "super_block_devices";
constexpr char kSuperPartitionGroups[] = "super_partition_groups";
constexpr char kUseDynamicPartitions[] = "use_dynamic_partitions";

std::string GetSetString(const std::string& vendor, const std::string& system) {
  auto vendor_parts = android::base::Tokenize(vendor, " ");
  auto system_parts = android::base::Tokenize(system, " ");
  std::set<std::string> together;
  for (const auto& part : vendor_parts) {
    together.insert(part);
  }
  for (const auto& part : system_parts) {
    together.insert(part);
  }
  // std::set keeps the elements ordered, which we want for the output
  return android::base::Join(together, " ");
}

std::string GetPartitionList(const MiscInfo& vendor_info,
                             const MiscInfo& system_info,
                             const std::string& key) {
  std::string vendor_list = "";
  if (Contains(vendor_info, key)) {
    vendor_list = vendor_info.find(key)->second;
  }
  std::string system_list = "";
  if (Contains(system_info, key)) {
    system_list = system_info.find(key)->second;
  }
  return GetSetString(vendor_list, system_list);
}

}  // namespace

Result<MiscInfo> ParseMiscInfo(const std::string& misc_info_contents) {
  auto lines = android::base::Split(misc_info_contents, "\n");
  MiscInfo misc_info;
  for (auto& line : lines) {
    line = android::base::Trim(line);
    if (line.size() == 0) {
      continue;
    }
    auto eq_pos = line.find('=');
    if (eq_pos == std::string::npos) {
      LOG(WARNING) << "Line in unknown format: \"" << line << "\"";
      continue;
    }
    // Not using android::base::Split here to only capture the first =
    const auto key = android::base::Trim(line.substr(0, eq_pos));
    const auto value = android::base::Trim(line.substr(eq_pos + 1));
    const bool duplicate = Contains(misc_info, key) && misc_info[key] != value;
    CF_EXPECTF(!duplicate,
               "Duplicate key with different value. key:\"{}\", previous "
               "value:\"{}\", this value:\"{}\"",
               key, misc_info[key], value);
    misc_info[key] = value;
  }
  return misc_info;
}

std::string WriteMiscInfo(const MiscInfo& misc_info) {
  std::stringstream out;
  for (const auto& entry : misc_info) {
    out << entry.first << "=" << entry.second << "\n";
  }
  return out.str();
}

// based on build/make/tools/releasetools/merge/merge_target_files.py
Result<MiscInfo> GetCombinedDynamicPartitions(const MiscInfo& vendor_info,
                                              const MiscInfo& system_info) {
  CF_EXPECT(
      Contains(vendor_info, kUseDynamicPartitions) &&
          Contains(system_info, kUseDynamicPartitions) &&
          vendor_info.find(kUseDynamicPartitions)->second == "true" &&
          system_info.find(kUseDynamicPartitions)->second == "true",
      "Both vendor and system builds must have use_dynamic_partitions=true");
  MiscInfo result;
  // copy where both files are equal
  for (const auto& key_val : vendor_info) {
    if (Contains(system_info, key_val.first) &&
        key_val.second == system_info.find(key_val.first)->second) {
      result[key_val.first] = key_val.second;
    }
  }

  result[kDynamicPartitions] =
      GetPartitionList(vendor_info, system_info, kDynamicPartitions);

  if (Contains(vendor_info, kSuperBlockDevices)) {
    result[kSuperBlockDevices] = vendor_info.find(kSuperBlockDevices)->second;
    for (const auto& block_device :
         android::base::Tokenize(result[kSuperBlockDevices], " ")) {
      const auto key = "super_" + block_device + "_device_size";
      CF_EXPECT(Contains(vendor_info, key));
      result[key] = vendor_info.find(key)->second;
    }
  }

  result[kSuperPartitionGroups] =
      vendor_info.find(kSuperPartitionGroups)->second;
  for (const auto& group :
       android::base::Tokenize(result[kSuperPartitionGroups], " ")) {
    const auto group_size_key = "super_" + group + "_group_size";
    CF_EXPECT(Contains(vendor_info, group_size_key));
    result[group_size_key] = vendor_info.find(group_size_key)->second;

    const auto partition_list_key = "super_" + group + "_partition_list";
    result[partition_list_key] =
        GetPartitionList(vendor_info, system_info, partition_list_key);
  }

  // TODO(chadreynolds): add vabc_cow_version logic if we need to support older
  // builds
  for (const auto& key :
       {"virtual_ab", "virtual_ab_retrofit", "lpmake", "super_metadata_device",
        "super_partition_error_limit", "super_partition_size"}) {
    if (Contains(vendor_info, key)) {
      result[key] = vendor_info.find(key)->second;
    }
  }
  return std::move(result);
}

void MergeInKeys(MiscInfo& target, const MiscInfo& source) {
  for (const auto& key_val : source) {
    target[key_val.first] = key_val.second;
  }
}

} // namespace cuttlefish
