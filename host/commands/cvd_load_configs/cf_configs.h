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

#pragma once
#include <string>
namespace cuttlefish {
class CFConfig {
 public:
  using Settings = struct {
    std::string assembly_dir;
    std::string instance_dir;
    int modem_simulator_count;
    bool resume;
    int blank_metadata_image_mb;
    int blank_sdcard_image_mb;
    std::string boot_image;
    std::string data_image;
    std::string init_boot_image;
    std::string metadata_image;
    std::string misc_image;
    std::string otheros_esp_image;
    std::string otheros_initramfs_path;
    std::string otheros_kernel_path;
    std::string otheros_root_image;
    std::string super_image;
    std::string vbmeta_image;
    std::string vbmeta_system_image;
    std::string vendor_boot_image;
    std::string ap_kernel_image;
    std::string ap_rootfs_image;
    int blank_data_image_mb;
    std::string bluetooth_controller_properties_file;
    std::string bluetooth_default_commands_file;
    std::string boot_slot;
    std::string bootloader;
    int camera_server_port;
    bool console;
    int cpus;
    std::string crosvm_binary;
    bool daemon;
    std::string data_policy;
    bool deprecated_boot_completed;
    std::string display0;
    std::string display1;
    std::string display2;
    std::string display3;
    int dpi;
    bool enable_audio;
    bool enable_bootanimation;
    bool enable_gpu_angle;
    bool enable_gpu_udmabuf;
    bool enable_host_bluetooth;
    bool enable_kernel_log;
    bool enable_minimal_mode;
    bool enable_modem_simulator;
    bool enable_sandbox;
    bool enable_vehicle_hal_grpc_server;
    std::string extra_bootconfig_args;
    std::string extra_kernel_cmdline;
    std::string fixed_location_file_path;
    int gdb_port;
    std::string gem5_binary_dir;
    std::string gem5_checkpoint_dir;
    std::string gem5_debug_file;
    std::string gem5_debug_flags;
    std::string gnss_file_path;
    std::string gpu_capture_binary;
    std::string gpu_mode;
    bool guest_enforce_security;
    std::string hwcomposer;
    std::string initramfs_path;
    std::string kernel_path;
    bool kgdb;
    int memory_mb;
    int modem_simulator_sim_type;
    bool netsim;
    bool netsim_bt;
    bool pause_in_bootloader;
    bool protected_vm;
    std::string qemu_binary_dir;
    bool record_screen;
    int refresh_rate_hz;
    bool restart_subprocesses;
    std::string ril_dns;
    bool rootcanal_attach_mode;
    std::string seccomp_policy_dir;
    std::string secure_hals;
    std::string serial_number;
    std::string setupwizard_mode;
    std::string sig_server_headers_file;
    bool smt;
    bool start_gnss_proxy;
    bool start_webrtc;
    bool start_webrtc_sig_server;
    std::string tcp_port_range;
    std::string udp_port_range;
    bool use_allocd;
    bool use_random_serial;
    bool use_sdcard;
    std::string userdata_format;
    std::string uuid;
    bool verify_sig_server_certificate;
    bool vhost_net;
    std::string vhost_user_mac80211_hwsim;
    std::string vm_manager;
    int vsock_guest_cid;
    std::string webrtc_assets_dir;
    std::string webrtc_certs_dir;
    std::string webrtc_device_id;
    bool webrtc_enable_adb_websocket;
    std::string webrtc_public_ip;
    std::string webrtc_sig_server_addr;
    std::string webrtc_sig_server_path;
    int webrtc_sig_server_port;
    bool webrtc_sig_server_secure;
    std::string wmediumd_config;
    int x_res;
    int y_res;
    int reboot_notification_fd;
    int base_instance_num;
    std::string file_verbosity;
    std::string instance_nums;
    int num_instances;
    std::string report_anonymous_usage_stats;
    bool run_file_discovery;
    std::string verbosity;
    std::string system_image_dir;
    std::string flagfile;
    std::string fromenv;
    std::string tryfromenv;
    std::string undefok;
    int tab_completion_columns;
    std::string tab_completion_word;
    bool help;
    bool helpfull;
    std::string helpmatch;
    std::string helpon;
    bool helppackage;
    bool helpshort;
    bool helpxml;
    bool version;
    std::string adb_mode;
    std::string config;
    std::string custom_action_config;
    std::string custom_actions;
    bool run_adb_connector;
  };
  void InitDefaults(CFConfig::Settings& settings);
};

}  // namespace cuttlefish
