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
#include "cf_configs_deserializer.h"
#include <iostream>

#define APPEND_HEADER(result, key) result << "--" << key << "=";

// std::cout << buff.str() <<std::endl;

#define SER_PARAM(location, key, result)  \
  {                                       \
    std::stringstream buff;               \
    APPEND_HEADER(buff, key);             \
    AppendField(location, buff);          \
    result.push_back(buff.str());         \
    std::cout << buff.str() << std::endl; \
  }

#define SER_INSTANCE_PARAM(insts, location, key, result, len) \
  {                                                           \
    std::stringstream buff;                                   \
    APPEND_HEADER(buff, key);                                 \
    for (int i = 0; i < len; i++) {                           \
      AppendField(insts[i].location, buff);                   \
      if (i != len - 1) buff << ",";                          \
    }                                                         \
    result.push_back(buff.str());                             \
    std::cout << buff.str() << std::endl;                     \
  }

#define SER_INSTANCE_PARAM_COMMA(insts, location, key, result, len) \
  {                                                                 \
    std::stringstream buff;                                         \
    APPEND_HEADER(buff, key);                                       \
    for (int i = 0; i < len; i++) {                                 \
      buff << "instance=" << i << ",";                              \
      AppendField(insts[i].location, buff);                         \
      if (i != len - 1) buff << ",";                                \
    }                                                               \
    result.push_back(buff.str());                                   \
    std::cout << buff.str() << std::endl;                           \
  }
/*std::cout<<buff.str()<<std::endl;*/

void AppendField(int val, std::stringstream &output) { output << val; }
void AppendField(std::string val, std::stringstream &output) { output << val; }
void AppendField(bool val, std::stringstream &output) {
  std::string sval = (val == true) ? "true" : "false";
  output << sval;
}
namespace cuttlefish {

void DeserializeConfigs(const CfConfigs<std::string, int, bool> &configs,
                        std::vector<std::string> &result) {
  int size = configs.instances.size();
  std::cout << "--------------Result --------- " << std::endl;
  std::cout << "--------------NUM_INST = " << size << std::endl;
  std::cout << "-------------------------------" << std::endl;
  // Manadatory configs , per file
  SER_PARAM(configs.name, "name", result);
  SER_PARAM(configs.num_instances, "num_instances", result);
  SER_PARAM(configs.instance_nums, "instance_nums", result);
  SER_PARAM(configs.base_instance_num, "base_instance_num", result);
  SER_PARAM(configs.assembly_dir, "assembly_dir", result);
  SER_PARAM(configs.instance_dir, "instance_dir", result);
  SER_PARAM(configs.binaries.system_image_dir, "system_image_dir", result);

  auto instances = configs.instances;

  SER_INSTANCE_PARAM(instances, vm.cpus, "cpus", result, size);
  SER_INSTANCE_PARAM(instances, vm.resume, "resume", result, size);
  SER_INSTANCE_PARAM(instances, vm.daemon, "daemon", result, size);
  SER_INSTANCE_PARAM(instances, vm.vm_manager, "vm_manager", result, size);
  SER_INSTANCE_PARAM(instances, vm.vsock_guest_cid, "vsock_guest_cid", result,
                     size);
  SER_INSTANCE_PARAM(instances, vm.enable_minimal_mode, "enable_minimal_mode",
                     result, size);
  SER_INSTANCE_PARAM(instances, vm.restart_subprocesses, "restart_subprocesses",
                     result, size);
  SER_INSTANCE_PARAM(instances, vm.setupwizard_mode, "setupwizard_mode", result,
                     size);
  SER_INSTANCE_PARAM(instances, vm.smt, "smt", result, size);
  SER_INSTANCE_PARAM(instances, vm.use_allocd, "use_allocd", result, size);
  SER_INSTANCE_PARAM(instances, vm.use_sdcard, "use_sdcard", result, size);
  SER_INSTANCE_PARAM(instances, vm.uuid, "uuid", result, size);
  SER_INSTANCE_PARAM(instances, vm.file_verbosity, "file_verbosity", result,
                     size);
  SER_INSTANCE_PARAM(instances, vm.verbosity, "verbosity", result, size);
  SER_INSTANCE_PARAM(instances, vm.run_file_discovery, "run_file_discovery",
                     result, size);
  SER_INSTANCE_PARAM(instances, vm.config, "config", result, size);
  SER_INSTANCE_PARAM(instances, vm.memory_mb, "memory_mb", result, size);
  SER_INSTANCE_PARAM(instances, vm.custom_action_config, "custom_action_config",
                     result, size);
  SER_INSTANCE_PARAM(instances, vm.custom_actions, "custom_actions", result,
                     size);

  SER_INSTANCE_PARAM(instances, vm.crosvm.binary_dir, "crosvm_binary", result,
                     size);
  SER_INSTANCE_PARAM(instances, vm.crosvm.seccomp_policy_dir,
                     "seccomp_policy_dir", result, size);
  SER_INSTANCE_PARAM(instances, vm.crosvm.enable_sandbox, "enable_sandbox",
                     result, size);

  SER_INSTANCE_PARAM(instances, vm.qemu.binary_dir, "qemu_binary_dir", result,
                     size);

  SER_INSTANCE_PARAM(instances, vm.gem5.binary_dir, "gem5_binary_dir", result,
                     size);
  SER_INSTANCE_PARAM(instances, vm.gem5.checkpoint_dir, "gem5_checkpoint_dir",
                     result, size);
  SER_INSTANCE_PARAM(instances, vm.gem5.debug_file, "gem5_debug_file", result,
                     size);
  SER_INSTANCE_PARAM(instances, vm.gem5.debug_flags, "gem5_debug_flags", result,
                     size);

  SER_INSTANCE_PARAM(instances, boot.boot_slot, "boot_slot", result, size);
  SER_INSTANCE_PARAM(instances, boot.bootloader, "bootloader", result, size);
  SER_INSTANCE_PARAM(instances, boot.deprecated_boot_completed,
                     "deprecated_boot_completed", result, size);
  SER_INSTANCE_PARAM(instances, boot.enable_bootanimation,
                     "enable_bootanimation", result, size);
  SER_INSTANCE_PARAM(instances, boot.extra_bootconfig_args,
                     "extra_bootconfig_args", result, size);
  SER_INSTANCE_PARAM(instances, boot.pause_in_bootloader, "pause_in_bootloader",
                     result, size);
  SER_INSTANCE_PARAM(instances, boot.reboot_notification_fd,
                     "reboot_notification_fd", result, size);

  SER_INSTANCE_PARAM(instances, boot.security.guest_enforce_security,
                     "guest_enforce_security", result, size);
  SER_INSTANCE_PARAM(instances, boot.security.use_random_serial,
                     "use_random_serial", result, size);
  SER_INSTANCE_PARAM(instances, boot.security.serial_number, "serial_number",
                     result, size);
  SER_INSTANCE_PARAM_COMMA(instances, boot.security.secure_hals, "secure_hals",
                           result, size);
  SER_INSTANCE_PARAM(instances, boot.security.protected_vm, "protected_vm",
                     result, size);
  SER_INSTANCE_PARAM(instances, boot.kernel.enable_kernel_log,
                     "enable_kernel_log", result, size);
  SER_INSTANCE_PARAM(instances, boot.kernel.kgdb, "kgdb", result, size);
  SER_INSTANCE_PARAM(instances, boot.kernel.gdb_port, "gdb_port", result, size);
  SER_INSTANCE_PARAM(instances, boot.kernel.console, "console", result, size);
  SER_INSTANCE_PARAM(instances, boot.kernel.extra_kernel_cmdline,
                     "extra_kernel_cmdline", result, size);
  SER_INSTANCE_PARAM(instances, boot.kernel.initramfs_path, "initramfs_path",
                     result, size);
  SER_INSTANCE_PARAM(instances, boot.kernel.kernel_path, "kernel_path", result,
                     size);

  SER_INSTANCE_PARAM(instances, disk.blank_metadata_image_mb,
                     "blank_metadata_image_mb", result, size);
  SER_INSTANCE_PARAM(instances, disk.blank_sdcard_image_mb,
                     "blank_sdcard_image_mb", result, size);
  SER_INSTANCE_PARAM(instances, disk.boot_image, "boot_image", result, size);
  SER_INSTANCE_PARAM(instances, disk.data_image, "data_image", result, size);
  SER_INSTANCE_PARAM(instances, disk.init_boot_image, "init_boot_image", result,
                     size);
  SER_INSTANCE_PARAM(instances, disk.metadata_image, "metadata_image", result,
                     size);
  SER_INSTANCE_PARAM(instances, disk.misc_image, "misc_image", result, size);
  SER_INSTANCE_PARAM(instances, disk.otheros_esp_image, "otheros_esp_image",
                     result, size);
  SER_INSTANCE_PARAM(instances, disk.otheros_initramfs_path,
                     "otheros_initramfs_path", result, size);
  SER_INSTANCE_PARAM(instances, disk.otheros_kernel_path, "otheros_kernel_path",
                     result, size);
  SER_INSTANCE_PARAM(instances, disk.otheros_root_image, "otheros_root_image",
                     result, size);
  SER_INSTANCE_PARAM(instances, disk.super_image, "super_image", result, size);
  SER_INSTANCE_PARAM(instances, disk.vbmeta_image, "vbmeta_image", result,
                     size);
  SER_INSTANCE_PARAM(instances, disk.vbmeta_system_image, "vbmeta_system_image",
                     result, size);
  SER_INSTANCE_PARAM(instances, disk.vendor_boot_image, "vendor_boot_image",
                     result, size);

  SER_INSTANCE_PARAM(instances, disk.data_image_params.data_policy,
                     "data_policy", result, size);
  SER_INSTANCE_PARAM(instances, disk.data_image_params.userdata_format,
                     "userdata_format", result, size);
  SER_INSTANCE_PARAM(instances, disk.data_image_params.blank_data_image_mb,
                     "blank_data_image_mb", result, size);

  SER_INSTANCE_PARAM(instances, graphics.hwcomposer, "hwcomposer", result,
                     size);
  SER_INSTANCE_PARAM(instances, graphics.gpu_mode, "gpu_mode", result, size);
  SER_INSTANCE_PARAM(instances, graphics.record_screen, "record_screen", result,
                     size);
  SER_INSTANCE_PARAM(instances, graphics.gpu_capture_binary,
                     "gpu_capture_binary", result, size);
  SER_INSTANCE_PARAM(instances, graphics.enable_gpu_udmabuf,
                     "enable_gpu_udmabuf", result, size);
  SER_INSTANCE_PARAM(instances, graphics.enable_gpu_angle, "enable_gpu_angle",
                     result, size);
  SER_INSTANCE_PARAM_COMMA(instances, graphics.display0, "display0", result,
                           size);
  SER_INSTANCE_PARAM_COMMA(instances, graphics.display1, "display1", result,
                           size);
  SER_INSTANCE_PARAM_COMMA(instances, graphics.display2, "display2", result,
                           size);
  SER_INSTANCE_PARAM_COMMA(instances, graphics.display3, "display3", result,
                           size);
  SER_INSTANCE_PARAM(instances, graphics.display_params.dpi, "dpi", result,
                     size);
  SER_INSTANCE_PARAM(instances, graphics.display_params.refresh_rate_hz,
                     "refresh_rate_hz", result, size);
  SER_INSTANCE_PARAM(instances, graphics.display_params.x_res, "x_res", result,
                     size);
  SER_INSTANCE_PARAM(instances, graphics.display_params.y_res, "y_res", result,
                     size);

  SER_INSTANCE_PARAM(instances, camera.camera_server_port, "camera_server_port",
                     result, size);

  SER_INSTANCE_PARAM(instances, connectivity.ril_dns, "ril_dns", result, size);
  SER_INSTANCE_PARAM(instances, connectivity.netsim, "netsim", result, size);
  SER_INSTANCE_PARAM(instances, connectivity.netsim_bt, "netsim_bt", result,
                     size);

  SER_INSTANCE_PARAM(instances, connectivity.wifi.ap_kernel_image,
                     "ap_kernel_image", result, size);
  SER_INSTANCE_PARAM(instances, connectivity.wifi.ap_rootfs_image,
                     "ap_rootfs_image", result, size);
  SER_INSTANCE_PARAM(instances, connectivity.wifi.vhost_net, "vhost_net",
                     result, size);
  SER_INSTANCE_PARAM(instances, connectivity.wifi.vhost_user_mac80211_hwsim,
                     "vhost_user_mac80211_hwsim", result, size);
  SER_INSTANCE_PARAM(instances, connectivity.wifi.wmediumd_config,
                     "wmediumd_config", result, size);

  SER_INSTANCE_PARAM(instances,
                     connectivity.bluetooth.controller_properties_file,
                     "bluetooth_controller_properties_file", result, size);
  SER_INSTANCE_PARAM(instances, connectivity.bluetooth.default_commands_file,
                     "bluetooth_default_commands_file", result, size);
  SER_INSTANCE_PARAM(instances, connectivity.bluetooth.rootcanal_attach_mode,
                     "rootcanal_attach_mode", result, size);
  SER_INSTANCE_PARAM(instances, connectivity.bluetooth.enable_host,
                     "enable_host_bluetooth", result, size);

  SER_INSTANCE_PARAM(instances, connectivity.modem_simulator.enable,
                     "enable_modem_simulator", result, size);
  SER_INSTANCE_PARAM(instances, connectivity.modem_simulator.sim_type,
                     "modem_simulator_sim_type", result, size);
  SER_INSTANCE_PARAM(instances, connectivity.modem_simulator.count,
                     "modem_simulator_count", result, size);

  SER_INSTANCE_PARAM(instances, audio.enable_audio, "enable_audio", result,
                     size);

  SER_INSTANCE_PARAM(instances, streaming.start, "start_webrtc", result, size);
  SER_INSTANCE_PARAM(instances, streaming.start_sig_server,
                     "start_webrtc_sig_server", result, size);
  SER_INSTANCE_PARAM(instances, streaming.device_id, "webrtc_device_id", result,
                     size);
  SER_INSTANCE_PARAM(instances, streaming.public_ip, "webrtc_public_ip", result,
                     size);
  SER_INSTANCE_PARAM(instances, streaming.enable_adb_websocket,
                     "webrtc_enable_adb_websocket", result, size);
  SER_INSTANCE_PARAM(instances, streaming.sig_server_headers_file,
                     "sig_server_headers_file", result, size);
  SER_INSTANCE_PARAM(instances, streaming.verify_sig_server_certificate,
                     "verify_sig_server_certificate", result, size);
  SER_INSTANCE_PARAM(instances, streaming.assets_dir, "webrtc_assets_dir",
                     result, size);
  SER_INSTANCE_PARAM(instances, streaming.certs_dir, "webrtc_certs_dir", result,
                     size);
  SER_INSTANCE_PARAM(instances, streaming.sig_server_addr,
                     "webrtc_sig_server_addr", result, size);
  SER_INSTANCE_PARAM(instances, streaming.sig_server_path,
                     "webrtc_sig_server_path", result, size);
  SER_INSTANCE_PARAM(instances, streaming.sig_server_port,
                     "webrtc_sig_server_port", result, size);
  SER_INSTANCE_PARAM(instances, streaming.sig_server_secure,
                     "webrtc_sig_server_secure", result, size);
  SER_INSTANCE_PARAM(instances, streaming.tcp_port_range, "tcp_port_range",
                     result, size);
  SER_INSTANCE_PARAM(instances, streaming.udp_port_range, "udp_port_range",
                     result, size);

  SER_INSTANCE_PARAM(instances, adb.run_adb_connector, "run_adb_connector",
                     result, size);
  SER_INSTANCE_PARAM(instances, adb.adb_mode, "adb_mode", result, size);

  SER_INSTANCE_PARAM(instances, vehicle.enable_hal_grpc_server,
                     "enable_vehicle_hal_grpc_server", result, size);

  SER_INSTANCE_PARAM(instances, location.start_gnss_proxy, "start_gnss_proxy",
                     result, size);
  SER_INSTANCE_PARAM(instances, location.fixed_location_file_path,
                     "fixed_location_file_path", result, size);
  SER_INSTANCE_PARAM(instances, location.gnss_file_path, "gnss_file_path",
                     result, size);

  SER_INSTANCE_PARAM(instances, metrics.report_anonymous_usage_stats,
                     "report_anonymous_usage_stats", result, size);
}

};  // namespace cuttlefish