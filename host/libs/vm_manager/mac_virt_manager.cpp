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

#include "host/libs/vm_manager/mac_virt_manager.h"

#include <string>
#include <unordered_map>

#include <fmt/format.h>
#include <vulkan/vulkan.h>

#include "common/libs/utils/result.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/kernel_args.h"
#include "host/libs/vm_manager/vm_manager.h"

namespace cuttlefish {
namespace vm_manager {

MacVirtManager::MacVirtManager() {}

bool MacVirtManager::IsSupported() {
#ifdef __APPLE__
  return true;
#else
  return false;
#endif
}

Result<std::unordered_map<std::string, std::string>>
MacVirtManager::ConfigureGraphics(
    const CuttlefishConfig::InstanceSpecific& instance) {
  // Override the default HAL search paths in all cases. We do this because
  // the HAL search path allows for fallbacks, and fallbacks in conjunction
  // with properities lead to non-deterministic behavior while loading the
  // HALs.

  std::unordered_map<std::string, std::string> bootconfig_args;
  auto gpu_mode = instance.gpu_mode();
  if (gpu_mode == kGpuModeGuestSwiftshader) {
    bootconfig_args = {
        {"androidboot.cpuvulkan.version", std::to_string(VK_API_VERSION_1_2)},
        {"androidboot.hardware.gralloc", "minigbm"},
        {"androidboot.hardware.hwcomposer", instance.hwcomposer()},
        {"androidboot.hardware.hwcomposer.display_finder_mode", "drm"},
        {"androidboot.hardware.egl", "angle"},
        {"androidboot.hardware.vulkan", "pastel"},
        // OpenGL ES 3.1
        {"androidboot.opengles.version", "196609"},
    };
  } else {
    return CF_ERR("Unknown gpu mode");
  }
  return bootconfig_args;
}

Result<std::unordered_map<std::string, std::string>>
MacVirtManager::ConfigureBootDevices(int /*num_disks*/, bool /*have_gpu*/) {
  return {{{"androidboot.boot_devices", "30000000.pci"}}};
}

Result<std::vector<MonitorCommand>> MacVirtManager::StartCommands(
    const CuttlefishConfig& config, std::vector<VmmDependencyCommand*>&) {
  const auto& instance = config.ForDefaultInstance();

  const auto& vmm_source = DefaultHostArtifactsPath("etc/cvd_mac_virt.swift");
  const auto& vmm_exe = instance.PerInstancePath("cvd_mac_virt");
  CF_EXPECT(Execute({"/usr/bin/swiftc", vmm_source, "-o", vmm_exe}) == 0);

  const auto& vmm_entitlements =
      DefaultHostArtifactsPath("etc/cvd_virtualization.entitlements");
  CF_EXPECT(Execute({"/usr/bin/codesign", "-s", "-", "-f", "--entitlements",
                     vmm_entitlements, vmm_exe}) == 0);

  Command vmm_cmd(vmm_exe);

  vmm_cmd.AddParameter("-cpus=", instance.cpus());
  vmm_cmd.AddParameter("-memory_mb=", instance.memory_mb());

  vmm_cmd.AddParameter("-kernel=", config.assembly_dir(), "/kernel");
  vmm_cmd.AddParameter("-ramdisk=", config.assembly_dir(), "/ramdisk");

  for (const auto& disk : instance.virtual_disk_paths()) {
    vmm_cmd.AddParameter("-disk=", disk);
  }

  for (const auto& display_config : instance.display_configs()) {
    vmm_cmd.AddParameter("-display=", display_config.width, ",",
                         display_config.height);
  }

  vmm_cmd.AddParameter("-console=", instance.kernel_log_pipe_name());
  if (instance.console()) {
    vmm_cmd.AddParameter("-console=", instance.console_out_pipe_name(), ",",
                         instance.console_in_pipe_name());
  } else {
    vmm_cmd.AddParameter("-console=", instance.kernel_log_pipe_name());
  }

  vmm_cmd.AddParameter("-console=", instance.logcat_pipe_name());

  vmm_cmd.AddParameter(
      "-console=", instance.PerInstanceInternalPath("keymaster_fifo_vm.out"),
      ",", instance.PerInstanceInternalPath("keymaster_fifo_vm.in"));
  vmm_cmd.AddParameter(
      "-console=", instance.PerInstanceInternalPath("gatekeeper_fifo_vm.out"),
      ",", instance.PerInstanceInternalPath("gatekeeper_fifo_vm.in"));

  vmm_cmd.AddParameter("-console=");
  vmm_cmd.AddParameter("-console=");
  vmm_cmd.AddParameter("-console=");
  vmm_cmd.AddParameter("-console=");
  vmm_cmd.AddParameter("-console=");
  vmm_cmd.AddParameter("-console=");
  vmm_cmd.AddParameter("-console=");
  vmm_cmd.AddParameter("-console=");
  vmm_cmd.AddParameter("-console=");

  auto cmdline = fmt::format(
      "{} androidboot.cpuvulkan.version=4202496 androidboot.ddr_size=4915MB "
      "androidboot.opengles.version=196609 androidboot.hardware.vulkan=pastel "
      "androidboot.boot_devices=30000000.pci androidboot.hardware.egl=angle "
      "androidboot.vsock_tombstone_port=6600 androidboot.wifi_mac_prefix=5554 "
      "androidboot.hardware.hwcomposer=ranchu androidboot.console=hvc0 "
      "console=hvc0 androidboot.enable_bootanimation=1 "
      "androidboot.hardware.hwcomposer.display_finder_mode=drm "
      "androidboot.hardware.gralloc=minigbm "
      "androidboot.enable_confirmationui=1 "
      "androidboot.serialno=CUTTLEFISHCVD011 "
      "androidboot.setupwizard_mode=DISABLED "
      "androidboot.hypervisor.vm.supported=0 "
      "androidboot.cuttlefish_config_server_port=6800 "
      "androidboot.ramdisk_hotswapped=1 "
      "androidboot.vendor.audiocontrol.server.cid=3 "
      "androidboot.vendor.audiocontrol.server.port=9410 "
      "androidboot.lcd_density=320 "
      "androidboot.hypervisor.protected_vm.supported=0 "
      "androidboot.fstab_suffix=cf.f2fs.cts androidboot.kernel_hotswapped=1 "
      "androidboot.hardware=cutf_cvm androidboot.hardware.platform=cutf_cvm "
      "loglevel=8 ANDROID_LOG_TAGS=*:v androidboot.force_normal_boot=1",
      fmt::join(KernelCommandLineFromConfig(config, instance), " "));
  vmm_cmd.AddParameter("-kernel_cmdline=", cmdline);

  std::vector<MonitorCommand> commands;
  commands.emplace_back(std::move(vmm_cmd), true);
  return commands;
}

}  // namespace vm_manager
}  // namespace cuttlefish
