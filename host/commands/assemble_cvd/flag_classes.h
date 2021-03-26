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
#pragma once

#include <string>
#include <vector>

#include "fruit/fruit.h"
#include "host/libs/config/fetcher_config.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {

// TODO(schuffelen): Remove this from the explicit component return types.
class KernelConfigReader;

// TODO(schuffelen): Move this elsewhere when the flag features start extending
// other classes.
fruit::Component<KernelConfigReader> getFlagFeaturesComponent(FetcherConfig*);

class FlagFeature {
public:
  FlagFeature() = default;
  virtual ~FlagFeature();

  /**
   * LoadFlags must be called on all dependencies before being called on this
   * instance.
   */
  virtual std::vector<FlagFeature*> FlagDependencies() = 0;
  virtual void LoadFlags() = 0;
};

class SystemImageDir : public FlagFeature {
public:
  INJECT(SystemImageDir()) = default;
  const std::string& SystemImageDirPath();

  // FlagFeature
  std::vector<FlagFeature*> FlagDependencies() override;
  void LoadFlags() override;
private:
  std::string system_image_dir_;
};

class ConfigFlag : public FlagFeature {
public:
  INJECT(ConfigFlag(SystemImageDir&));

  // FlagFeature
  std::vector<FlagFeature*> FlagDependencies() override;
  void LoadFlags() override;
private:
  SystemImageDir& system_image_dir_;
};

class SystemImages : public FlagFeature {
public:
  INJECT(SystemImages(SystemImageDir&, ConfigFlag&));
  // TODO(schuffelen): Split out dynamically created ones when there is an
  // assembly feature superclass.
  const std::string& BootImage();
  const std::string& DataImage();
  const std::string& SuperImage();
  const std::string& MiscImage();
  const std::string& MetadataImage();
  const std::string& VendorBootImage();
  const std::string& VbmetaImage();
  const std::string& VbmetaSystemImage();
  const std::string& EspImage();

  // FlagFeature
  std::vector<FlagFeature*> FlagDependencies() override;
  void LoadFlags() override;
private:
  SystemImageDir& system_image_dir_;
  ConfigFlag& config_flag_;

  std::string boot_image_;
  std::string data_image_;
  std::string super_image_;
  std::string misc_image_;
  std::string metadata_image_;
  std::string vendor_boot_image_;
  std::string vbmeta_image_;
  std::string vbmeta_system_image_;
  std::string esp_image_;
};

class KernelParams : public FlagFeature {
public:
  INJECT(KernelParams(FetcherConfig&, ConfigFlag&));
  const std::string& KernelPath();
  const std::string& InitramfsPath();

  //FlagFeature
  std::vector<FlagFeature*> FlagDependencies() override;
  void LoadFlags() override;
private:
  FetcherConfig& fetcher_config_;
  ConfigFlag& config_flag_;

  std::string kernel_path_;
  std::string initramfs_path_;
};

struct KernelConfig {
  Arch target_arch;
  bool bootconfig_supported;
};

class KernelConfigReader : public FlagFeature {
public:
  INJECT(KernelConfigReader(KernelParams&, SystemImages&));
  const KernelConfig& Config();

  //FlagFeature
  std::vector<FlagFeature*> FlagDependencies() override;
  void LoadFlags() override;
private:
  KernelParams& kernel_params_;
  SystemImages& system_images_;

  KernelConfig ReadKernelConfig();

  KernelConfig kernel_config_;
};

} // namespace cuttlefish
