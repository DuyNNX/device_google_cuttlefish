/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include "host/commands/assemble_cvd/boot_image_utils.h"

#include <string.h>
#include <unistd.h>

#include <sstream>

#include <android-base/logging.h>

#include "common/libs/utils/subprocess.h"

namespace cuttlefish {
bool RepackBootImage(std::string foreign_kernel_path,
                     std::string boot_image_path,
                     std::string new_boot_image_path) {
  // TODO makesure that the boot image doesn't continually get regenerated
  LOG(ERROR) << foreign_kernel_path;
  LOG(ERROR) << boot_image_path;
  LOG(ERROR) << new_boot_image_path;
  return false;
}
bool RepackVendorBootImage(std::string foreign_ramdisk_path,
                           std::string vendor_boot_image_path,
		           std::string new_vendor_boot_image_path) {
  // TODO makesure that the boot image doesn't continually get regenerated
  LOG(ERROR) << foreign_ramdisk_path;
  LOG(ERROR) << vendor_boot_image_path;
  LOG(ERROR) << new_vendor_boot_image_path;
  return false;
}
bool RepackVendorBootImageWithEmptyRamdisk(
    std::string vendor_boot_image_path,
    std::string new_vendor_boot_image_path) {
  // TODO makesure that the boot image doesn't continually get regenerated
  LOG(ERROR) << vendor_boot_image_path;
  LOG(ERROR) << new_vendor_boot_image_path;
  return false;
}
}  // namespace cuttlefish
