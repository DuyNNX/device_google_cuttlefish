/*
 * Copyright (C) 2022 The Android Open Source Project
 *
 std::string * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 std::string * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once
#include <string>
#include <vector>

namespace cuttlefish {
struct StructuredConfigs {
  std::string name = "profileName";
  int num_instances = 1;
  std::string instance_nums = "";
  int base_instance_num = 1;
  std::string assembly_dir =
      "/usr/local/google/home/moelsherif/cuttlefish_assembly";
  std::string instance_dir = "/usr/local/google/home/moelsherif/cuttlefish";
  struct binaries {
    std::string system_image_dir = "";
  };

  struct instance {
    struct vm {
      int cpus = 2;
      bool resume = true;
      bool daemon = false;
      std::string vm_manager = "";
      int vsock_guest_cid = 3;
      bool enable_minimal_mode = false;
      bool restart_subprocesses = true;
      std::string setupwizard_mode = "DISABLED";
      bool smt = false;
      bool use_allocd = false;
      bool use_sdcard = true;
      std::string uuid = "699acfc4-c8c4-11e7-882b-5065f31dc101";
      std::string file_verbosity = "DEBUG";
      std::string verbosity = "INFO";
      bool run_file_discovery = true;
      std::string flagfile = "";
      std::string fromenv = "";
      std::string tryfromenv = "";
      std::string undefok = "";
      int tab_completion_columns = 80;
      std::string tab_completion_word = "";
      std::string config = "phone";
      int memory_mb = 2048;
      std::string custom_action_config = "";
      std::string custom_actions = "";
      struct vm_manager_crosvm {
        std::string crosvm_binary =
            "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
            "linux-x86/bin/crosvm";
        std::string seccomp_policy_dir =
            "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
            "linux-x86/usr/share/crosvm/x86_64-linux-gnu/seccomp";
        bool enable_sandbox = false;
      };
      struct vm_manager_qemu {
        std::string qemu_binary_dir = "/usr/bin";
      };
      struct vm_manager_gem5 {
        std::string gem5_binary_dir =
            "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
            "linux-x86/bin/gem5";
        std::string gem5_checkpoint_dir = "";
        std::string gem5_debug_file = "";
        std::string gem5_debug_flags = "";
      };
    };
    struct reporting {
      bool help = false;
      bool helpfull = false;
      std::string helpmatch = "";
      std::string helpon = "";
      bool helppackage = false;
      bool helpshort = false;
      bool helpxml = false;
      bool version = false;
    };
    struct boot {
      std::string boot_slot = "";
      std::string bootloader = "";
      bool deprecated_boot_completed = false;
      bool enable_bootanimation = true;
      std::string extra_bootconfig_args = "";
      bool pause_in_bootloader = false;
      int reboot_notification_fd = -1;
      struct security {
        bool guest_enforce_security = true;
        bool use_random_serial = false;
        std::string serial_number = "CUTTLEFISHCVD01";
        std::string secure_hals = "keymint;gatekeeper";
        bool protected_vm = false;
      };
      struct kernel {
        bool enable_kernel_log = true;
        bool kgdb = false;
        int gdb_port = 0;
        bool console = false;
        std::string extra_kernel_cmdline = "";
        std::string initramfs_path = "";
        std::string kernel_path = "";
      };
    };
    struct disk {
      int blank_metadata_image_mb = 16;
      int blank_sdcard_image_mb = 2048;
      std::string boot_image = "";
      std::string data_image = "";
      std::string init_boot_image = "";
      std::string metadata_image = "";
      std::string misc_image = "";
      std::string otheros_esp_image = "";
      std::string otheros_initramfs_path = "";
      std::string otheros_kernel_path = "";
      std::string otheros_root_image = "";
      std::string super_image = "";
      std::string vbmeta_image = "";
      std::string vbmeta_system_image = "";
      std::string vendor_boot_image = "";
      struct data_image_configs {
        std::string data_policy = "use_existing";
        std::string userdata_format = "f2fs";
        int blank_data_image_mb = 0;
      };
    };
    struct graphics {
      std::string hwcomposer = "auto";
      std::string gpu_mode = "auto";
      bool record_screen = false;
      std::string gpu_capture_binary = "";
      bool enable_gpu_udmabuf = false;
      bool enable_gpu_angle = false;
      std::string display0 = "";
      std::string display1 = "";
      std::string display2 = "";
      std::string display3 = "";
      struct display_configs {
        int dpi = 320;
        int refresh_rate_hz = 60;
        int x_res = 720;
        int y_res = 1280;
      };
    };
    struct camera {
      int camera_server_port = 0;
    };
    struct connectivity {
      std::string ril_dns = "8.8.8.8";
      bool netsim = false;
      bool netsim_bt = false;
      struct wifi {
        std::string ap_kernel_image =
            "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
            "linux-x86/etc/openwrt/images/kernel_for_openwrt";
        std::string ap_rootfs_image =
            "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
            "linux-x86/etc/openwrt/images/openwrt_rootfs";
        bool vhost_net = false;
        std::string vhost_user_mac80211_hwsim = "";
        std::string wmediumd_config = "";
      };
      struct bluetooth {
        std::string bluetooth_controller_properties_file =
            "etc/rootcanal/data/controller_properties.json";
        std::string bluetooth_default_commands_file =
            "etc/rootcanal/data/default_commands";
        bool rootcanal_attach_mode = false;
        bool enable_host_bluetooth = true;
      };
      struct modem_simulator {
        bool enable_modem_simulator = true;
        int modem_simulator_sim_type = 1;
        int modem_simulator_count = 1;
      };
    };
    struct audio {
      bool enable_audio = true;
    };
    struct streaming {
      bool start_webrtc = false;
      bool start_webrtc_sig_server = true;
      std::string webrtc_device_id = "cvd-{num}";
      std::string webrtc_public_ip = "0.0.0.0";
      bool webrtc_enable_adb_websocket = false;
      std::string sig_server_headers_file = "";
      bool verify_sig_server_certificate = false;
      std::string webrtc_assets_dir =
          "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
          "linux-x86/usr/share/webrtc/assets";
      std::string webrtc_certs_dir =
          "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
          "linux-x86/usr/share/webrtc/certs";
      std::string webrtc_sig_server_addr = "";
      std::string webrtc_sig_server_path = "/register_device";
      int webrtc_sig_server_port = 443;
      bool webrtc_sig_server_secure = true;
      std::string tcp_port_range = "15550=15558";
      std::string udp_port_range = "15550=15558";
    };
    struct adb {
      bool run_adb_connector = true;
      std::string adb_mode = "vsock_half_tunnel";
    };
    struct vehicle {
      bool enable_vehicle_hal_grpc_server = true;
    };
    struct location {
      bool start_gnss_proxy = true;
      std::string fixed_location_file_path = "";
      std::string gnss_file_path = "";
    };
    struct metrics {
      std::string report_anonymous_usage_stats = "";
    };
  };

  std::vector<instance> instances;
};
};  // namespace cuttlefish
