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

#include <signal.h>
#include <chrono>
#include <ctime>
#include <deque>
#include <fstream>
#include <iostream>
#include <memory>
#include <mutex>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <gflags/gflags.h>

#include <common/libs/fs/shared_buf.h>
#include <common/libs/fs/shared_fd.h>
#include <common/libs/fs/shared_select.h>
#include <host/libs/config/cuttlefish_config.h>
#include <host/libs/config/logging.h>

#include <iostream>
#include "cf_configs.h"
#include "common/libs/utils/files.h"

namespace cuttlefish {

void CFConfig::InitDefaults(UnstructuredConfigs& settings) {
  settings.assembly_dir =
      "/usr/local/google/home/moelsherif/cuttlefish_assembly";
  settings.instance_dir = "/usr/local/google/home/moelsherif/cuttlefish";
  settings.modem_simulator_count = 1;
  settings.resume = true;
  settings.blank_metadata_image_mb = 16;
  settings.blank_sdcard_image_mb = 2048;
  settings.boot_image = "";
  settings.data_image = "";
  settings.init_boot_image = "";
  settings.metadata_image = "";
  settings.misc_image = "";
  settings.otheros_esp_image = "";
  settings.otheros_initramfs_path = "";
  settings.otheros_kernel_path = "";
  settings.otheros_root_image = "";
  settings.super_image = "";
  settings.vbmeta_image = "";
  settings.vbmeta_system_image = "";
  settings.vendor_boot_image = "";
  settings.ap_kernel_image =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/linux-x86/"
      "etc/openwrt/images/kernel_for_openwrt";
  settings.ap_rootfs_image =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/linux-x86/"
      "etc/openwrt/images/openwrt_rootfs";
  settings.blank_data_image_mb = 0;
  settings.bluetooth_controller_properties_file =
      "etc/rootcanal/data/controller_properties.json";
  settings.bluetooth_default_commands_file =
      "etc/rootcanal/data/default_commands";
  settings.boot_slot = "";
  settings.bootloader = "";
  settings.camera_server_port = 0;
  settings.console = false;
  settings.cpus = 2;
  settings.crosvm_binary =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/linux-x86/"
      "bin/crosvm";
  settings.daemon = false;
  settings.data_policy = "use_existing";
  settings.deprecated_boot_completed = false;
  settings.display0 = "";
  settings.display1 = "";
  settings.display2 = "";
  settings.display3 = "";
  settings.dpi = 320;
  settings.enable_audio = true;
  settings.enable_bootanimation = true;
  settings.enable_gpu_angle = false;
  settings.enable_gpu_udmabuf = false;
  settings.enable_host_bluetooth = true;
  settings.enable_kernel_log = true;
  settings.enable_minimal_mode = false;
  settings.enable_modem_simulator = true;
  settings.enable_sandbox = false;
  settings.enable_vehicle_hal_grpc_server = true;
  settings.extra_bootconfig_args = "";
  settings.extra_kernel_cmdline = "";
  settings.fixed_location_file_path = "";
  settings.gdb_port = 0;
  settings.gem5_binary_dir =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/linux-x86/"
      "bin/gem5";
  settings.gem5_checkpoint_dir = "";
  settings.gem5_debug_file = "";
  settings.gem5_debug_flags = "";
  settings.gnss_file_path = "";
  settings.gpu_capture_binary = "";
  settings.gpu_mode = "auto";
  settings.guest_enforce_security = true;
  settings.hwcomposer = "auto";
  settings.initramfs_path = "";
  settings.kernel_path = "";
  settings.kgdb = false;
  settings.memory_mb = 2048;
  settings.modem_simulator_sim_type = 1;
  settings.netsim = false;
  settings.netsim_bt = false;
  settings.pause_in_bootloader = false;
  settings.protected_vm = false;
  settings.qemu_binary_dir = "/usr/bin";
  settings.record_screen = false;
  settings.refresh_rate_hz = 60;
  settings.restart_subprocesses = true;
  settings.ril_dns = "8.8.8.8";
  settings.rootcanal_attach_mode = false;
  settings.seccomp_policy_dir =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/linux-x86/"
      "usr/share/crosvm/x86_64-linux-gnu/seccomp";
  settings.secure_hals = "keymintgatekeeper";
  settings.serial_number = "CUTTLEFISHCVD01";
  settings.setupwizard_mode = "DISABLED";
  settings.sig_server_headers_file = "";
  settings.smt = false;
  settings.start_gnss_proxy = true;
  settings.start_webrtc = false;
  settings.start_webrtc_sig_server = true;
  settings.tcp_port_range = "15809:18:00";
  settings.udp_port_range = "15809:18:00";
  settings.use_allocd = false;
  settings.use_random_serial = false;
  settings.use_sdcard = true;
  settings.userdata_format = "f2fs";
  settings.uuid = "699acfc4-c8c4-11e7-882b-5065f31dc101";
  settings.verify_sig_server_certificate = false;
  settings.vhost_net = false;
  settings.vhost_user_mac80211_hwsim = "";
  settings.vm_manager = "";
  settings.vsock_guest_cid = 3;
  settings.webrtc_assets_dir =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/linux-x86/"
      "usr/share/webrtc/assets";
  settings.webrtc_certs_dir =
      "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/linux-x86/"
      "usr/share/webrtc/certs";
  settings.webrtc_device_id = "cvd-{num}";
  settings.webrtc_enable_adb_websocket = false;
  settings.webrtc_public_ip = "0.0.0.0";
  settings.webrtc_sig_server_addr = "";
  settings.webrtc_sig_server_path = "/register_device";
  settings.webrtc_sig_server_port = 443;
  settings.webrtc_sig_server_secure = true;
  settings.wmediumd_config = "";
  settings.x_res = 720;
  settings.y_res = 1280;
  settings.reboot_notification_fd = -1;
  settings.base_instance_num = 1;
  settings.file_verbosity = "DEBUG";
  settings.instance_nums = "";
  settings.num_instances = 1;
  settings.report_anonymous_usage_stats = "";
  settings.run_file_discovery = true;
  settings.verbosity = "INFO";
  settings.system_image_dir = "";
  settings.flagfile = "";
  settings.fromenv = "";
  settings.tryfromenv = "";
  settings.undefok = "";
  settings.tab_completion_columns = 80;
  settings.tab_completion_word = "";
  settings.help = false;
  settings.helpfull = false;
  settings.helpmatch = "";
  settings.helpon = "";
  settings.helppackage = false;
  settings.helpshort = false;
  settings.helpxml = false;
  settings.version = false;
  settings.adb_mode = "vsock_half_tunnel";
  settings.config = "phone";
  settings.custom_action_config = "";
  settings.custom_actions = "";
  settings.run_adb_connector = true;
}

void ReadJsonConfigs(std::string& file_path, std::string& result) {
  if (!FileExists(file_path)) {
    std::cout << "File doesn't Exist "
              << "\n";
    return;
  }
  std::fstream ifile(file_path);
  if (!ifile.is_open()) {
    std::cout << "Failed to open file "
              << "\n";
    return;
  }

  std::string strline;
  while (getline(ifile, strline)) {
    result += strline;
  }
  ifile.close();

  std::cout << "Loading file completed"
            << "\n";
  return;
}

bool validateJsonConfigs(const UnstructuredConfigs& settings) { return true; }

bool containsValidSettings(const UnstructuredConfigs& settings) { return true; }

bool readSettingsFromJson(const Json::Value& json,
                          UnstructuredConfigs& settings) {
  UnstructuredConfigs new_settings;
  new_settings.num_instances = json["num_instances"].asInt();
  new_settings.instance_nums = json["instance_nums"].asString();
  new_settings.base_instance_num = json["base_instance_num"].asDouble();

  if (containsValidSettings(new_settings)) {
    settings = new_settings;
    return true;
  } else {
    return false;
  }
}

}  // namespace cuttlefish
