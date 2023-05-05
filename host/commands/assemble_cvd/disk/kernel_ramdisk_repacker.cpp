/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include "host/commands/assemble_cvd/disk/disk.h"

#include <string>

#include <fruit/fruit.h>
#include <gflags/gflags.h>

#include "common/libs/utils/files.h"
#include "host/commands/assemble_cvd/boot_image_utils.h"
#include "host/commands/assemble_cvd/vendor_dlkm_utils.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/feature.h"
#include "host/libs/vm_manager/gem5_manager.h"

namespace cuttlefish {

class KernelRamdiskRepackerImpl : public KernelRamdiskRepacker {
 public:
  INJECT(KernelRamdiskRepackerImpl(
      const CuttlefishConfig& config,
      const CuttlefishConfig::InstanceSpecific& instance))
      : config_(config), instance_(instance) {}

  // SetupFeature
  std::string Name() const override { return "KernelRamdiskRepacker"; }
  std::unordered_set<SetupFeature*> Dependencies() const override { return {}; }
  bool Enabled() const override {
    // If we are booting a protected VM, for now, assume that image repacking
    // isn't trusted. Repacking requires resigning the image and keys from an
    // android host aren't trusted.
    return !instance_.protected_vm();
  }

 protected:
  bool RepackVendorDLKM(const std::string& superimg_build_dir,
                        const std::string& vendor_dlkm_build_dir,
                        const std::string& ramdisk_path) {
    const auto new_vendor_dlkm_img =
        superimg_build_dir + "/vendor_dlkm_repacked.img";
    const auto tmp_vendor_dlkm_img = new_vendor_dlkm_img + ".tmp";
    if (!EnsureDirectoryExists(vendor_dlkm_build_dir).ok()) {
      LOG(ERROR) << "Failed to create directory " << vendor_dlkm_build_dir;
      return false;
    }
    const auto ramdisk_stage_dir = instance_.instance_dir() + "/ramdisk_staged";
    if (!SplitRamdiskModules(ramdisk_path, ramdisk_stage_dir,
                             vendor_dlkm_build_dir)) {
      LOG(ERROR) << "Failed to move ramdisk modules to vendor_dlkm";
      return false;
    }
    // TODO(b/149866755) For now, we assume that vendor_dlkm is ext4. Add
    // logic to handle EROFS once the feature stablizes.
    if (!BuildVendorDLKM(vendor_dlkm_build_dir, false, tmp_vendor_dlkm_img)) {
      LOG(ERROR) << "Failed to build vendor_dlkm image from "
                 << vendor_dlkm_build_dir;
      return false;
    }
    if (ReadFile(tmp_vendor_dlkm_img) == ReadFile(new_vendor_dlkm_img)) {
      LOG(INFO) << "vendor_dlkm unchanged, skip super image rebuilding.";
      return true;
    }
    if (!RenameFile(tmp_vendor_dlkm_img, new_vendor_dlkm_img).ok()) {
      return false;
    }
    const auto new_super_img = instance_.new_super_image();
    if (!Copy(instance_.super_image(), new_super_img)) {
      PLOG(ERROR) << "Failed to copy super image " << instance_.super_image()
                  << " to " << new_super_img;
      return false;
    }
    if (!RepackSuperWithVendorDLKM(new_super_img, new_vendor_dlkm_img)) {
      LOG(ERROR) << "Failed to repack super image with new vendor dlkm image.";
      return false;
    }
    if (!RebuildVbmetaVendor(new_vendor_dlkm_img,
                             instance_.new_vbmeta_vendor_dlkm_image())) {
      LOG(ERROR) << "Failed to rebuild vbmeta vendor.";
      return false;
    }
    SetCommandLineOptionWithMode("super_image", new_super_img.c_str(),
                                 google::FlagSettingMode::SET_FLAGS_DEFAULT);
    SetCommandLineOptionWithMode(
        "vbmeta_vendor_dlkm_image",
        instance_.new_vbmeta_vendor_dlkm_image().c_str(),
        google::FlagSettingMode::SET_FLAGS_DEFAULT);
    return true;
  }
  bool Setup() override {
    if (!FileHasContent(instance_.boot_image())) {
      LOG(ERROR) << "File not found: " << instance_.boot_image();
      return false;
    }
    // The init_boot partition is be optional for testing boot.img
    // with the ramdisk inside.
    if (!FileHasContent(instance_.init_boot_image())) {
      LOG(WARNING) << "File not found: " << instance_.init_boot_image();
    }

    if (!FileHasContent(instance_.vendor_boot_image())) {
      LOG(ERROR) << "File not found: " << instance_.vendor_boot_image();
      return false;
    }

    // Repacking a boot.img doesn't work with Gem5 because the user must always
    // specify a vmlinux instead of an arm64 Image, and that file can be too
    // large to be repacked. Skip repack of boot.img on Gem5, as we need to be
    // able to extract the ramdisk.img in a later stage and so this step must
    // not fail (..and the repacked kernel wouldn't be used anyway).
    if (instance_.kernel_path().size() &&
        config_.vm_manager() != vm_manager::Gem5Manager::name()) {
      const std::string new_boot_image_path = instance_.new_boot_image();
      bool success =
          RepackBootImage(instance_.kernel_path(), instance_.boot_image(),
                          new_boot_image_path, instance_.instance_dir());
      if (!success) {
        LOG(ERROR) << "Failed to regenerate the boot image with the new kernel";
        return false;
      }
      SetCommandLineOptionWithMode("boot_image", new_boot_image_path.c_str(),
                                   google::FlagSettingMode::SET_FLAGS_DEFAULT);
    }

    if (instance_.kernel_path().size() || instance_.initramfs_path().size()) {
      const std::string new_vendor_boot_image_path =
          instance_.new_vendor_boot_image();
      // Repack the vendor boot images if kernels and/or ramdisks are passed in.
      if (instance_.initramfs_path().size()) {
        const auto superimg_build_dir = instance_.instance_dir() + "/superimg";
        const auto ramdisk_repacked =
            instance_.instance_dir() + "/ramdisk_repacked";
        if (!Copy(instance_.initramfs_path(), ramdisk_repacked)) {
          LOG(ERROR) << "Failed to copy " << instance_.initramfs_path()
                     << " to " << ramdisk_repacked;
          return false;
        }
        const auto vendor_dlkm_build_dir = superimg_build_dir + "/vendor_dlkm";
        if (!RepackVendorDLKM(superimg_build_dir, vendor_dlkm_build_dir,
                              ramdisk_repacked)) {
          return false;
        }
        bool success = RepackVendorBootImage(
            ramdisk_repacked, instance_.vendor_boot_image(),
            new_vendor_boot_image_path, config_.assembly_dir(),
            instance_.bootconfig_supported());
        if (!success) {
          LOG(ERROR) << "Failed to regenerate the vendor boot image with the "
                        "new ramdisk";
        } else {
          // This control flow implies a kernel with all configs built in.
          // If it's just the kernel, repack the vendor boot image without a
          // ramdisk.
          bool success = RepackVendorBootImageWithEmptyRamdisk(
              instance_.vendor_boot_image(), new_vendor_boot_image_path,
              config_.assembly_dir(), instance_.bootconfig_supported());
          if (!success) {
            LOG(ERROR) << "Failed to regenerate the vendor boot image without "
                          "a ramdisk";
            return false;
          }
        }
        SetCommandLineOptionWithMode(
            "vendor_boot_image", new_vendor_boot_image_path.c_str(),
            google::FlagSettingMode::SET_FLAGS_DEFAULT);
      }
    }
    return true;
  }

 private:
  const CuttlefishConfig& config_;
  const CuttlefishConfig::InstanceSpecific& instance_;
};

fruit::Component<fruit::Required<const CuttlefishConfig,
                                 const CuttlefishConfig::InstanceSpecific>,
                 KernelRamdiskRepacker>
KernelRamdiskRepackerComponent() {
  return fruit::createComponent()
      .addMultibinding<SetupFeature, KernelRamdiskRepackerImpl>()
      .bind<KernelRamdiskRepacker, KernelRamdiskRepackerImpl>();
}

}  // namespace cuttlefish
