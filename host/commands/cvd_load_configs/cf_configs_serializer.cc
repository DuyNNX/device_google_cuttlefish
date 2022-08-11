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
#include "cf_configs_serializer.h"
#include <iostream>
#include "cf_configs_map.h"

#define APPEND_HEADER(result, key) result << "--" << key << "=";

// std::cout << buff.str() <<std::endl;

#define SER_PARAM(location, key, result) \
  {                                      \
    std::stringstream buff;              \
    APPEND_HEADER(buff, #key);           \
    AppendField(location.key, buff);     \
    result.push_back(buff.str());        \
  }

#define SER_INSTANCE_PARAM(insts, location, key, result, len) \
  {                                                           \
    std::stringstream buff;                                   \
    APPEND_HEADER(buff, #key);                                \
    for (int i = 0; i < len; i++) {                           \
      AppendField(insts[i].location.key, buff);               \
      if (i != len - 1) buff << ",";                          \
    }                                                         \
    result.push_back(buff.str());                             \
  }

/*std::cout<<buff.str()<<std::endl;*/

void AppendField(int val, std::stringstream &output) { output << val; }
void AppendField(std::string val, std::stringstream &output) { output << val; }
void AppendField(bool val, std::stringstream &output) {
  std::string sval = (val == true) ? "true" : "false";
  output << sval;
}
namespace cuttlefish {

void SerializeConfigs(StructuredConfigs<std::string, int, bool> &configs,
                      std::vector<std::string> result) {
  // Manadatory configs , per file
  SER_PARAM(configs, name, result);
  SER_PARAM(configs, num_instances, result);
  SER_PARAM(configs, instance_nums, result);
  SER_PARAM(configs, assembly_dir, result);
  SER_PARAM(configs, instance_dir, result);
  SER_PARAM(configs.binaries_configs, system_image_dir, result);

  int size = configs.instances_configs.size();
  auto instances = configs.instances_configs;

  std::cout << "--------------Result --------- " << std::endl;
  std::cout << "--------------NUM_INST = " << size << std::endl;
  std::cout << "-------------------------------" << std::endl;
  SER_INSTANCE_PARAM(instances, vm_configs, cpus, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, resume, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, daemon, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, vm_manager, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, vsock_guest_cid, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, enable_minimal_mode, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, restart_subprocesses, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, setupwizard_mode, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, smt, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, use_allocd, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, use_sdcard, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, uuid, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, file_verbosity, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, verbosity, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, run_file_discovery, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, flagfile, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, fromenv, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, tryfromenv, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, undefok, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, tab_completion_columns, result,
                     size);
  SER_INSTANCE_PARAM(instances, vm_configs, tab_completion_word, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, config, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, memory_mb, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, custom_action_config, result, size);
  SER_INSTANCE_PARAM(instances, vm_configs, custom_actions, result, size);

  SER_INSTANCE_PARAM(instances, vm_configs.crosvmManager, crosvm_binary, result,
                     size);
  SER_INSTANCE_PARAM(instances, vm_configs.crosvmManager, seccomp_policy_dir,
                     result, size);
  SER_INSTANCE_PARAM(instances, vm_configs.crosvmManager, enable_sandbox,
                     result, size);

  SER_INSTANCE_PARAM(instances, vm_configs.qemuManager, qemu_binary_dir, result,
                     size);

  SER_INSTANCE_PARAM(instances, vm_configs.gem5Manager, gem5_binary_dir, result,
                     size);
  SER_INSTANCE_PARAM(instances, vm_configs.gem5Manager, gem5_checkpoint_dir,
                     result, size);
  SER_INSTANCE_PARAM(instances, vm_configs.gem5Manager, gem5_debug_file, result,
                     size);
  SER_INSTANCE_PARAM(instances, vm_configs.gem5Manager, gem5_debug_flags,
                     result, size);

  SER_INSTANCE_PARAM(instances, rporting_ronfigs, help, result, size);
  SER_INSTANCE_PARAM(instances, rporting_ronfigs, helpfull, result, size);
  SER_INSTANCE_PARAM(instances, rporting_ronfigs, helpmatch, result, size);
  SER_INSTANCE_PARAM(instances, rporting_ronfigs, helpon, result, size);
  SER_INSTANCE_PARAM(instances, rporting_ronfigs, helppackage, result, size);
  SER_INSTANCE_PARAM(instances, rporting_ronfigs, helpshort, result, size);
  SER_INSTANCE_PARAM(instances, rporting_ronfigs, helpxml, result, size);
  SER_INSTANCE_PARAM(instances, rporting_ronfigs, version, result, size);

  SER_INSTANCE_PARAM(instances, boot_configs, boot_slot, result, size);
  SER_INSTANCE_PARAM(instances, boot_configs, bootloader, result, size);
  SER_INSTANCE_PARAM(instances, boot_configs, deprecated_boot_completed, result,
                     size);
  SER_INSTANCE_PARAM(instances, boot_configs, enable_bootanimation, result,
                     size);
  SER_INSTANCE_PARAM(instances, boot_configs, extra_bootconfig_args, result,
                     size);
  SER_INSTANCE_PARAM(instances, boot_configs, pause_in_bootloader, result,
                     size);
  SER_INSTANCE_PARAM(instances, boot_configs, reboot_notification_fd, result,
                     size);

  SER_INSTANCE_PARAM(instances, boot_configs.security, guest_enforce_security,
                     result, size);
  SER_INSTANCE_PARAM(instances, boot_configs.security, use_random_serial,
                     result, size);
  SER_INSTANCE_PARAM(instances, boot_configs.security, serial_number, result,
                     size);
  SER_INSTANCE_PARAM(instances, boot_configs.security, secure_hals, result,
                     size);
  SER_INSTANCE_PARAM(instances, boot_configs.security, protected_vm, result,
                     size);
  SER_INSTANCE_PARAM(instances, boot_configs.kernel, enable_kernel_log, result,
                     size);
  SER_INSTANCE_PARAM(instances, boot_configs.kernel, kgdb, result, size);
  SER_INSTANCE_PARAM(instances, boot_configs.kernel, gdb_port, result, size);
  SER_INSTANCE_PARAM(instances, boot_configs.kernel, console, result, size);
  SER_INSTANCE_PARAM(instances, boot_configs.kernel, extra_kernel_cmdline,
                     result, size);
  SER_INSTANCE_PARAM(instances, boot_configs.kernel, initramfs_path, result,
                     size);
  SER_INSTANCE_PARAM(instances, boot_configs.kernel, kernel_path, result, size);

  SER_INSTANCE_PARAM(instances, disk_configs, blank_metadata_image_mb, result,
                     size);
  SER_INSTANCE_PARAM(instances, disk_configs, blank_sdcard_image_mb, result,
                     size);
  SER_INSTANCE_PARAM(instances, disk_configs, boot_image, result, size);
  SER_INSTANCE_PARAM(instances, disk_configs, data_image, result, size);
  SER_INSTANCE_PARAM(instances, disk_configs, init_boot_image, result, size);
  SER_INSTANCE_PARAM(instances, disk_configs, metadata_image, result, size);
  SER_INSTANCE_PARAM(instances, disk_configs, misc_image, result, size);
  SER_INSTANCE_PARAM(instances, disk_configs, otheros_esp_image, result, size);
  SER_INSTANCE_PARAM(instances, disk_configs, otheros_initramfs_path, result,
                     size);
  SER_INSTANCE_PARAM(instances, disk_configs, otheros_kernel_path, result,
                     size);
  SER_INSTANCE_PARAM(instances, disk_configs, otheros_root_image, result, size);
  SER_INSTANCE_PARAM(instances, disk_configs, super_image, result, size);
  SER_INSTANCE_PARAM(instances, disk_configs, vbmeta_image, result, size);
  SER_INSTANCE_PARAM(instances, disk_configs, vbmeta_system_image, result,
                     size);
  SER_INSTANCE_PARAM(instances, disk_configs, vendor_boot_image, result, size);

  SER_INSTANCE_PARAM(instances, disk_configs.data_image_configs, data_policy,
                     result, size);
  SER_INSTANCE_PARAM(instances, disk_configs.data_image_configs,
                     userdata_format, result, size);
  SER_INSTANCE_PARAM(instances, disk_configs.data_image_configs,
                     blank_data_image_mb, result, size);

  SER_INSTANCE_PARAM(instances, graphics_configs, hwcomposer, result, size);
  SER_INSTANCE_PARAM(instances, graphics_configs, gpu_mode, result, size);
  SER_INSTANCE_PARAM(instances, graphics_configs, record_screen, result, size);
  SER_INSTANCE_PARAM(instances, graphics_configs, gpu_capture_binary, result,
                     size);
  SER_INSTANCE_PARAM(instances, graphics_configs, enable_gpu_udmabuf, result,
                     size);
  SER_INSTANCE_PARAM(instances, graphics_configs, enable_gpu_angle, result,
                     size);
  SER_INSTANCE_PARAM(instances, graphics_configs, display0, result, size);
  SER_INSTANCE_PARAM(instances, graphics_configs, display1, result, size);
  SER_INSTANCE_PARAM(instances, graphics_configs, display2, result, size);
  SER_INSTANCE_PARAM(instances, graphics_configs, display3, result, size);

  SER_INSTANCE_PARAM(instances, graphics_configs.display_configs, dpi, result,
                     size);
  SER_INSTANCE_PARAM(instances, graphics_configs.display_configs,
                     refresh_rate_hz, result, size);
  SER_INSTANCE_PARAM(instances, graphics_configs.display_configs, x_res, result,
                     size);
  SER_INSTANCE_PARAM(instances, graphics_configs.display_configs, y_res, result,
                     size);

  SER_INSTANCE_PARAM(instances, camera_configs, camera_server_port, result,
                     size);

  SER_INSTANCE_PARAM(instances, connectivityConfigs, ril_dns, result, size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs, netsim, result, size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs, netsim_bt, result, size);

  SER_INSTANCE_PARAM(instances, connectivityConfigs.wifi, ap_kernel_image,
                     result, size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs.wifi, ap_rootfs_image,
                     result, size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs.wifi, vhost_net, result,
                     size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs.wifi,
                     vhost_user_mac80211_hwsim, result, size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs.wifi, wmediumd_config,
                     result, size);

  SER_INSTANCE_PARAM(instances, connectivityConfigs.bluetooth,
                     bluetooth_controller_properties_file, result, size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs.bluetooth,
                     bluetooth_default_commands_file, result, size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs.bluetooth,
                     rootcanal_attach_mode, result, size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs.bluetooth,
                     enable_host_bluetooth, result, size);

  SER_INSTANCE_PARAM(instances, connectivityConfigs.modem_simulator,
                     enable_modem_simulator, result, size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs.modem_simulator,
                     modem_simulator_sim_type, result, size);
  SER_INSTANCE_PARAM(instances, connectivityConfigs.modem_simulator,
                     modem_simulator_count, result, size);

  SER_INSTANCE_PARAM(instances, audio_configs, enable_audio, result, size);

  SER_INSTANCE_PARAM(instances, streaming_configs, start_webrtc, result, size);
  SER_INSTANCE_PARAM(instances, streaming_configs, start_webrtc_sig_server,
                     result, size);
  SER_INSTANCE_PARAM(instances, streaming_configs, webrtc_device_id, result,
                     size);
  SER_INSTANCE_PARAM(instances, streaming_configs, webrtc_public_ip, result,
                     size);
  SER_INSTANCE_PARAM(instances, streaming_configs, webrtc_enable_adb_websocket,
                     result, size);
  SER_INSTANCE_PARAM(instances, streaming_configs, sig_server_headers_file,
                     result, size);
  SER_INSTANCE_PARAM(instances, streaming_configs,
                     verify_sig_server_certificate, result, size);
  SER_INSTANCE_PARAM(instances, streaming_configs, webrtc_assets_dir, result,
                     size);
  SER_INSTANCE_PARAM(instances, streaming_configs, webrtc_certs_dir, result,
                     size);
  SER_INSTANCE_PARAM(instances, streaming_configs, webrtc_sig_server_addr,
                     result, size);
  SER_INSTANCE_PARAM(instances, streaming_configs, webrtc_sig_server_path,
                     result, size);
  SER_INSTANCE_PARAM(instances, streaming_configs, webrtc_sig_server_port,
                     result, size);
  SER_INSTANCE_PARAM(instances, streaming_configs, webrtc_sig_server_secure,
                     result, size);
  SER_INSTANCE_PARAM(instances, streaming_configs, tcp_port_range, result,
                     size);
  SER_INSTANCE_PARAM(instances, streaming_configs, udp_port_range, result,
                     size);

  SER_INSTANCE_PARAM(instances, adb_configs, run_adb_connector, result, size);
  SER_INSTANCE_PARAM(instances, adb_configs, adb_mode, result, size);

  SER_INSTANCE_PARAM(instances, vehicle_configs, enable_vehicle_hal_grpc_server,
                     result, size);

  SER_INSTANCE_PARAM(instances, location_configs, start_gnss_proxy, result,
                     size);
  SER_INSTANCE_PARAM(instances, location_configs, fixed_location_file_path,
                     result, size);
  SER_INSTANCE_PARAM(instances, location_configs, gnss_file_path, result, size);

  SER_INSTANCE_PARAM(instances, metrics_configs, report_anonymous_usage_stats,
                     result, size);
}

};  // namespace cuttlefish