/*
 * Copyright (C) 2019 The Android Open Source Project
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
#include "host/commands/assemble_cvd/flag_classes.h"

#include <fstream>
#include <string>
#include <vector>

#include "android-base/logging.h"
#include "android-base/strings.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/subprocess.h"
#include "gflags/gflags.h"
#include "host/libs/vm_manager/crosvm_manager.h"
#include "host/libs/vm_manager/qemu_manager.h"
#include "json/json.h"
#include "json/writer.h"

using google::FlagSettingMode::SET_FLAGS_DEFAULT;

namespace cuttlefish {

FlagFeature::~FlagFeature() = default;

}

DEFINE_string(system_image_dir, cuttlefish::DefaultGuestImagePath(""),
              "Location of the system partition images.");

namespace cuttlefish {

const std::string& SystemImageDir::SystemImageDirPath() {
  return system_image_dir_;
}

std::vector<FlagFeature*> SystemImageDir::FlagDependencies() { return {}; }

void SystemImageDir::LoadFlags() { system_image_dir_ = FLAGS_system_image_dir; }

}  // namespace cuttlefish

DEFINE_string(config, "phone",
              "Config preset name. Will automatically set flag fields "
              "using the values from this file of presets. See "
              "device/google/cuttlefish/shared/config/config_*.json "
              "for possible values.");

namespace cuttlefish {

ConfigFlag::ConfigFlag(SystemImageDir& system_image_dir)
    : system_image_dir_(system_image_dir) {}

std::vector<FlagFeature*> ConfigFlag::FlagDependencies() {
  return {&system_image_dir_};
}

static bool IsFlagSet(const std::string& flag) {
  return !gflags::GetCommandLineFlagInfoOrDie(flag.c_str()).is_default;
}

// TODO(schuffelen): Resolve case where both ConfigFlag and another
// FlagFeature both try to set the same flag default.
void ConfigFlag::LoadFlags() {
  std::string config_preset = FLAGS_config;  // The name of the preset config.
  std::string config_file_path;  // The path to the preset config JSON.
  std::set<std::string> allowed_config_presets;
  for (const std::string& file :
       DirectoryContents(DefaultHostArtifactsPath("etc/cvd_config"))) {
    std::string_view local_file(file);
    if (android::base::ConsumePrefix(&local_file, "cvd_config_") &&
        android::base::ConsumeSuffix(&local_file, ".json")) {
      allowed_config_presets.emplace(local_file);
    }
  }

  // If the user specifies a --config name, then use that config
  // preset option.
  std::string android_info_path =
      system_image_dir_.SystemImageDirPath() + "/android-info.txt";
  if (IsFlagSet("config")) {
    if (!allowed_config_presets.count(config_preset)) {
      LOG(FATAL) << "Invalid --config option '" << config_preset
                 << "'. Valid options: "
                 << android::base::Join(allowed_config_presets, ",");
    }
  } else if (FileExists(android_info_path)) {
    // Otherwise try to load the correct preset using android-info.txt.
    std::ifstream ifs(android_info_path);
    if (ifs.is_open()) {
      std::string android_info;
      ifs >> android_info;
      std::string_view local_android_info(android_info);
      if (android::base::ConsumePrefix(&local_android_info, "config=")) {
        config_preset = local_android_info;
      }
      if (!allowed_config_presets.count(config_preset)) {
        LOG(WARNING) << android_info_path
                     << " contains invalid config preset: '"
                     << local_android_info << "'. Defaulting to 'phone'.";
        config_preset = "phone";
      }
    }
  }
  LOG(INFO) << "Launching CVD using --config='" << config_preset << "'.";

  config_file_path = DefaultHostArtifactsPath("etc/cvd_config/cvd_config_" +
                                              config_preset + ".json");
  Json::Value config;
  Json::CharReaderBuilder builder;
  std::ifstream ifs(config_file_path);
  std::string errorMessage;
  if (!Json::parseFromStream(builder, ifs, &config, &errorMessage)) {
    LOG(FATAL) << "Could not read config file " << config_file_path << ": "
               << errorMessage;
  }
  for (const std::string& flag : config.getMemberNames()) {
    std::string value;
    if (flag == "custom_actions") {
      Json::StreamWriterBuilder factory;
      value = Json::writeString(factory, config[flag]);
    } else {
      value = config[flag].asString();
    }
    if (gflags::SetCommandLineOptionWithMode(flag.c_str(), value.c_str(),
                                             SET_FLAGS_DEFAULT)
            .empty()) {
      LOG(FATAL) << "Error setting flag '" << flag << "'.";
    }
  }
}

}  // namespace cuttlefish

DEFINE_string(boot_image, "",
              "Location of cuttlefish boot image. If empty it is assumed to be "
              "boot.img in the directory specified by -system_image_dir.");
DEFINE_string(data_image, "", "Location of the data partition image.");
DEFINE_string(super_image, "", "Location of the super partition image.");
DEFINE_string(misc_image, "",
              "Location of the misc partition image. If the image does not "
              "exist, a blank new misc partition image is created.");
DEFINE_string(metadata_image, "",
              "Location of the metadata partition image "
              "to be generated.");
DEFINE_string(
    vendor_boot_image, "",
    "Location of cuttlefish vendor boot image. If empty it is assumed to "
    "be vendor_boot.img in the directory specified by -system_image_dir.");
DEFINE_string(vbmeta_image, "",
              "Location of cuttlefish vbmeta image. If empty it is assumed to "
              "be vbmeta.img in the directory specified by -system_image_dir.");
DEFINE_string(
    vbmeta_system_image, "",
    "Location of cuttlefish vbmeta_system image. If empty it is assumed to "
    "be vbmeta_system.img in the directory specified by -system_image_dir.");
DEFINE_string(esp, "", "Path to ESP partition image (FAT formatted)");

namespace cuttlefish {

SystemImages::SystemImages(SystemImageDir& system_image_dir,
                           ConfigFlag& config_flag)
    : system_image_dir_(system_image_dir), config_flag_(config_flag) {}

const std::string& SystemImages::BootImage() { return boot_image_; }
const std::string& SystemImages::DataImage() { return data_image_; }
const std::string& SystemImages::SuperImage() { return super_image_; }
const std::string& SystemImages::MiscImage() { return misc_image_; }
const std::string& SystemImages::MetadataImage() { return metadata_image_; }
const std::string& SystemImages::VendorBootImage() {
  return vendor_boot_image_;
}
const std::string& SystemImages::VbmetaImage() { return vbmeta_image_; }
const std::string& SystemImages::VbmetaSystemImage() {
  return vbmeta_system_image_;
}
const std::string& SystemImages::EspImage() { return esp_image_; }

std::vector<FlagFeature*> SystemImages::FlagDependencies() {
  return {&system_image_dir_, &config_flag_};
}

void SystemImages::LoadFlags() {
  const auto& system_image_dir = system_image_dir_.SystemImageDirPath();
  CHECK(!system_image_dir.empty()) << "--system_image_dir must be specified.";

  // If user did not specify location of either of these files, expect them to
  // be placed in --system_image_dir location.
  std::string default_boot_image = system_image_dir + "/boot.img";
  SetCommandLineOptionWithMode("boot_image", default_boot_image.c_str(),
                               google::FlagSettingMode::SET_FLAGS_DEFAULT);
  std::string default_data_image = system_image_dir + "/userdata.img";
  SetCommandLineOptionWithMode("data_image", default_data_image.c_str(),
                               google::FlagSettingMode::SET_FLAGS_DEFAULT);
  std::string default_metadata_image = system_image_dir + "/metadata.img";
  SetCommandLineOptionWithMode("metadata_image", default_metadata_image.c_str(),
                               google::FlagSettingMode::SET_FLAGS_DEFAULT);
  std::string default_super_image = system_image_dir + "/super.img";
  SetCommandLineOptionWithMode("super_image", default_super_image.c_str(),
                               google::FlagSettingMode::SET_FLAGS_DEFAULT);
  std::string default_misc_image = system_image_dir + "/misc.img";
  SetCommandLineOptionWithMode("misc_image", default_misc_image.c_str(),
                               google::FlagSettingMode::SET_FLAGS_DEFAULT);
  std::string default_vendor_boot_image = system_image_dir + "/vendor_boot.img";
  SetCommandLineOptionWithMode("vendor_boot_image",
                               default_vendor_boot_image.c_str(),
                               google::FlagSettingMode::SET_FLAGS_DEFAULT);
  std::string default_vbmeta_image = system_image_dir + "/vbmeta.img";
  SetCommandLineOptionWithMode("vbmeta_image", default_vbmeta_image.c_str(),
                               google::FlagSettingMode::SET_FLAGS_DEFAULT);
  std::string default_vbmeta_system_image =
      system_image_dir + "/vbmeta_system.img";
  SetCommandLineOptionWithMode("vbmeta_system_image",
                               default_vbmeta_system_image.c_str(),
                               google::FlagSettingMode::SET_FLAGS_DEFAULT);

  boot_image_ = FLAGS_boot_image;
  data_image_ = FLAGS_data_image;
  super_image_ = FLAGS_super_image;
  misc_image_ = FLAGS_misc_image;
  metadata_image_ = FLAGS_metadata_image;
  vendor_boot_image_ = FLAGS_vendor_boot_image;
  vbmeta_image_ = FLAGS_vbmeta_image;
  vbmeta_system_image_ = FLAGS_vbmeta_system_image;
  esp_image_ = FLAGS_esp;
}

}  // namespace cuttlefish

DEFINE_string(kernel_path, "",
              "Path to the kernel. Overrides the one from the boot image");
DEFINE_string(initramfs_path, "", "Path to the initramfs");

namespace cuttlefish {

KernelParams::KernelParams(FetcherConfig& fetcher_config,
                           ConfigFlag& config_flag)
    : fetcher_config_(fetcher_config), config_flag_(config_flag) {}

const std::string& KernelParams::KernelPath() { return kernel_path_; }
const std::string& KernelParams::InitramfsPath() { return initramfs_path_; }

std::vector<FlagFeature*> KernelParams::FlagDependencies() {
  return {&config_flag_};
}

constexpr char kKernelDefaultPath[] = "kernel";
constexpr char kInitramfsImg[] = "initramfs.img";
void KernelParams::LoadFlags() {
  const auto& discovered_kernel =
      fetcher_config_.FindCvdFileWithSuffix(kKernelDefaultPath);
  const auto& discovered_ramdisk =
      fetcher_config_.FindCvdFileWithSuffix(kInitramfsImg);

  SetCommandLineOptionWithMode("kernel_path", discovered_kernel.c_str(),
                               SET_FLAGS_DEFAULT);

  SetCommandLineOptionWithMode("initramfs_path", discovered_ramdisk.c_str(),
                               SET_FLAGS_DEFAULT);

  kernel_path_ = FLAGS_kernel_path;
  initramfs_path_ = FLAGS_initramfs_path;
}

KernelConfigReader::KernelConfigReader(KernelParams& kernel_params,
                                       SystemImages& system_images)
    : kernel_params_(kernel_params), system_images_(system_images) {}

const KernelConfig& KernelConfigReader::Config() { return kernel_config_; }

std::vector<FlagFeature*> KernelConfigReader::FlagDependencies() {
  return {&kernel_params_, &system_images_};
}

#ifdef __ANDROID__
KernelConfig KernelConfigReader::ReadKernelConfig() {
  KernelConfig kernel_config;
  // QEMU isn't on Android, so always follow host arch
  kernel_config.target_arch = HostArch();
  kernel_config.bootconfig_supported = true;
  return kernel_config;
}
#else
KernelConfig KernelConfigReader::ReadKernelConfig() {
  KernelConfig kernel_config;
  // extract-ikconfig can be called directly on the boot image since it looks
  // for the ikconfig header in the image before extracting the config list.
  // This code is liable to break if the boot image ever includes the
  // ikconfig header outside the kernel.
  const auto& kernel_image_path = kernel_params_.KernelPath().size()
                                      ? kernel_params_.KernelPath()
                                      : system_images_.BootImage();

  Command ikconfig_cmd(HostBinaryPath("extract-ikconfig"));
  ikconfig_cmd.AddParameter(kernel_image_path);

  std::string current_path = StringFromEnv("PATH", "");
  std::string bin_folder = DefaultHostArtifactsPath("bin");
  ikconfig_cmd.SetEnvironment({"PATH=" + current_path + ":" + bin_folder});

  std::string ikconfig_path =
      StringFromEnv("TEMP", "/tmp") + "/ikconfig.XXXXXX";
  auto ikconfig_fd = SharedFD::Mkstemp(&ikconfig_path);
  CHECK(ikconfig_fd->IsOpen())
      << "Unable to create ikconfig file: " << ikconfig_fd->StrError();
  ikconfig_cmd.RedirectStdIO(Subprocess::StdIOChannel::kStdOut, ikconfig_fd);

  auto ikconfig_proc = ikconfig_cmd.Start();
  CHECK(ikconfig_proc.Started() && ikconfig_proc.Wait() == 0)
      << "Failed to extract ikconfig from " << kernel_image_path;

  std::string config = ReadFile(ikconfig_path);

  if (config.find("\nCONFIG_ARM=y") != std::string::npos) {
    kernel_config.target_arch = Arch::Arm;
  } else if (config.find("\nCONFIG_ARM64=y") != std::string::npos) {
    kernel_config.target_arch = Arch::Arm64;
  } else if (config.find("\nCONFIG_X86_64=y") != std::string::npos) {
    kernel_config.target_arch = Arch::X86_64;
  } else if (config.find("\nCONFIG_X86=y") != std::string::npos) {
    kernel_config.target_arch = Arch::X86;
  } else {
    LOG(FATAL) << "Unknown target architecture";
  }
  kernel_config.bootconfig_supported =
      config.find("\nCONFIG_BOOT_CONFIG=y") != std::string::npos;

  unlink(ikconfig_path.c_str());

  return kernel_config;
}
#endif  // #ifdef __ANDROID__

void KernelConfigReader::LoadFlags() { kernel_config_ = ReadKernelConfig(); }

}  // namespace cuttlefish

DEFINE_string(vm_manager, "",
              "What virtual machine manager to use, one of {qemu_cli, crosvm}");

namespace cuttlefish {

VmManagerFlag::VmManagerFlag(KernelConfigReader& kernel_config_reader)
    : kernel_config_reader_(kernel_config_reader) {}

const std::string& VmManagerFlag::VmManager() { return vm_manager_; }

std::vector<FlagFeature*> VmManagerFlag::FlagDependencies() {
  return {&kernel_config_reader_};
}

void VmManagerFlag::LoadFlags() {
  const auto& arch = kernel_config_reader_.Config().target_arch;
  if (IsHostCompatible(arch)) {
    using vm_manager::CrosvmManager;
    SetCommandLineOptionWithMode("vm_manager", CrosvmManager::name().c_str(),
                                 SET_FLAGS_DEFAULT);
  } else {
    using vm_manager::QemuManager;
    SetCommandLineOptionWithMode("vm_manager", QemuManager::name().c_str(),
                                 SET_FLAGS_DEFAULT);
  }
  vm_manager_ = FLAGS_vm_manager;
}

}  // namespace cuttlefish
