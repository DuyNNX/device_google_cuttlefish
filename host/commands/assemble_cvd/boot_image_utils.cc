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
#include "host/libs/config/cuttlefish_config.h"

#include <string.h>
#include <unistd.h>

#include <sstream>

#include <android-base/logging.h>

#include "common/libs/utils/files.h"
#include "common/libs/utils/subprocess.h"

#define TMP_EXTENSION (".tmp")
// TODO make constants and enums out of all the magic numbers/strings
// TODO make sure that the boot images doesn't continually get regenerated
namespace cuttlefish {
namespace {
std::string ExtractValue(std::string dictionary, std::string key) {
  std::size_t index = dictionary.find(key);
  if (index != std::string::npos) {
    std::size_t end_index = dictionary.find('\n', index + key.length());
    if (end_index != std::string::npos) {
      return dictionary.substr(index + key.length(),
          end_index - index - key.length());
    }
  }
  return "";
}

bool DeleteTmpFileIfNotChanged(std::string tmp_file, std::string current_file) {
  if(!cuttlefish::FileExists(current_file) ||
      cuttlefish::ReadFile(current_file) != cuttlefish::ReadFile(tmp_file)) {
    if(!cuttlefish::RenameFile(tmp_file, current_file)) {
      LOG(ERROR) << "Unable to delete " << current_file;
      return false;
    }
    LOG(DEBUG) << "Updated " << current_file;
  } else {
    LOG(DEBUG) << "Didn't update " << current_file;
    cuttlefish::RemoveFile(tmp_file);
  }

  return true;
}
}

bool RepackBootImage(std::string foreign_kernel_path,
                     std::string boot_image_path,
                     std::string new_boot_image_path,
		     std::string build_dir) {
  auto tmp_boot_image_path = new_boot_image_path + TMP_EXTENSION;
  auto unpack_path = cuttlefish::DefaultHostArtifactsPath("bin/unpack_bootimg");
  cuttlefish::Command unpack_cmd(unpack_path);
  unpack_cmd.AddParameter("--boot_img");
  unpack_cmd.AddParameter(boot_image_path);
  unpack_cmd.AddParameter("--out");
  unpack_cmd.AddParameter(build_dir);
  int success = unpack_cmd.Start().Wait();
  if (success != 0) {
    LOG(ERROR) << "Unable to run unpack_bootimg. Exited with status " << success;
    return false;
  }

  auto repack_path = cuttlefish::DefaultHostArtifactsPath("bin/mkbootimg");
  cuttlefish::Command repack_cmd(repack_path);
  repack_cmd.AddParameter("--kernel");
  repack_cmd.AddParameter(foreign_kernel_path);
  repack_cmd.AddParameter("--ramdisk");
  repack_cmd.AddParameter(build_dir + "/ramdisk");
  repack_cmd.AddParameter("--header_version");
  repack_cmd.AddParameter("3");
  repack_cmd.AddParameter("-o");
  repack_cmd.AddParameter(tmp_boot_image_path);
  success = repack_cmd.Start().Wait();
  if (success != 0) {
    LOG(ERROR) << "Unable to run mkbootimg. Exited with status " << success;
    return false;
  }

  if(!cuttlefish::FileExists(new_boot_image_path) ||
      cuttlefish::ReadFile(new_boot_image_path) != cuttlefish::ReadFile(tmp_boot_image_path)) {
    if(!cuttlefish::RenameFile(tmp_boot_image_path, new_boot_image_path)) {
      LOG(ERROR) << "Unable to delete the old boot image.";
      return false;
    }
    LOG(DEBUG) << "Updated boot image.";
  } else {
    LOG(DEBUG) << "Didn't update boot image.";
    cuttlefish::RemoveFile(tmp_boot_image_path);
  }

  return true;
}

bool RepackVendorBootImage(std::string foreign_ramdisk_path,
                           std::string vendor_boot_image_path,
		           std::string new_vendor_boot_image_path,
		           std::string build_dir) {
  auto tmp_vendor_boot_image_path = new_vendor_boot_image_path + TMP_EXTENSION;
  auto unpack_path = cuttlefish::DefaultHostArtifactsPath("bin/unpack_bootimg");
  cuttlefish::Command unpack_cmd(unpack_path);
  unpack_cmd.AddParameter("--boot_img");
  unpack_cmd.AddParameter(vendor_boot_image_path);
  unpack_cmd.AddParameter("--out");
  unpack_cmd.AddParameter(build_dir);
  auto output_file = cuttlefish::SharedFD::Creat(build_dir + "/vendor_boot_params", 0666);
  if (!output_file->IsOpen()) {
    LOG(ERROR) << "Unable to create intermediate params file: "
               << output_file->StrError();
    return false;
  }
  unpack_cmd.RedirectStdIO(cuttlefish::Subprocess::StdIOChannel::kStdOut, output_file);
  int success = unpack_cmd.Start().Wait();
  if (success != 0) {
    LOG(ERROR) << "Unable to run unpack_bootimg. Exited with status " << success;
    return false;
  }

  std::string vendor_boot_params = cuttlefish::ReadFile(build_dir + "/vendor_boot_params");
  auto kernel_cmdline = "\"" + ExtractValue(vendor_boot_params, "vendor command line args: ") + "\"";

  auto repack_path = cuttlefish::DefaultHostArtifactsPath("bin/mkbootimg");
  cuttlefish::Command repack_cmd(repack_path);
  repack_cmd.AddParameter("--vendor_ramdisk");
  repack_cmd.AddParameter(foreign_ramdisk_path);
  repack_cmd.AddParameter("--header_version");
  repack_cmd.AddParameter("3");
  repack_cmd.AddParameter("--cmdline");
  repack_cmd.AddParameter(kernel_cmdline);
  repack_cmd.AddParameter("--vendor_boot");
  repack_cmd.AddParameter(tmp_vendor_boot_image_path);
  repack_cmd.AddParameter("--dtb");
  repack_cmd.AddParameter(build_dir + "/dtb");
  success = repack_cmd.Start().Wait();
  if (success != 0) {
    LOG(ERROR) << "Unable to run mkbootimg. Exited with status " << success;
    return false;
  }

  if(!cuttlefish::FileExists(new_vendor_boot_image_path) ||
      cuttlefish::ReadFile(new_vendor_boot_image_path) != cuttlefish::ReadFile(tmp_vendor_boot_image_path)) {
    if(!cuttlefish::RenameFile(tmp_vendor_boot_image_path, new_vendor_boot_image_path)) {
      LOG(ERROR) << "Unable to delete the old vendor boot image.";
      return false;
    }
    LOG(DEBUG) << "Updated vendor boot image.";
  } else {
    LOG(DEBUG) << "Didn't update vendor boot image.";
    cuttlefish::RemoveFile(tmp_vendor_boot_image_path);
  }

  return true;
}

bool RepackVendorBootImageWithEmptyRamdisk(
    std::string vendor_boot_image_path,
    std::string new_vendor_boot_image_path,
    std::string build_dir) {
  auto empty_ramdisk_file = cuttlefish::SharedFD::Creat(build_dir + "/empty_ramdisk", 0666);
  return RepackVendorBootImage(build_dir + "/empty_ramdisk", vendor_boot_image_path,
      new_vendor_boot_image_path, build_dir);
}
}  // namespace cuttlefish
