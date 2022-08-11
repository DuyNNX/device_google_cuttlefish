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

// Common configs paramneters
#define CF_CONFIGS_NAME "profileName"
#define CF_CONFIGS_FORMAT "structured"
#define CF_CONFIGS_NUM_INSTANCES 1
#define CF_CONFIGS_INSTANCE_NUMS ""
#define CF_CONFIGS_BASE_INSTANCE_NUM 1
#define CF_CONFIGS_ASSEMBLY_DIR \
  StringFromEnv("HOME", ".") + "/cuttlefish_assembly"
#define CF_CONFIGS_INSTANCE_DIR StringFromEnv("HOME", ".") + "/cuttlefish"

#define CF_CONFIGS_SYSTEM_IMAGE_DIR ""

// Instance specific parameters
//  VM default parameters
#define CF_CONFIGS_CPUS 2
#define CF_CONFIGS_RESUME true
#define CF_CONFIGS_DAEMON false
#define CF_CONFIGS_VM_MANAGER ""
#define CF_CONFIGS_VSOCK_GUEST_CID cuttlefish::GetDefaultVsockCid()
#define CF_CONFIGS_ENABLE_MINIMAL_MODE false
#define CF_CONFIGS_RESTART_SUBPROCESSES true
#define CF_CONFIGS_SETUPWIZARD_MODE "DISABLED"
#define CF_CONFIGS_SMT false
#define CF_CONFIGS_USE_ALLOCD false
#define CF_CONFIGS_USE_SDCARD true
#define CF_CONFIGS_UUID \
  cuttlefish::ForCurrentInstance(cuttlefish::kDefaultUuidPrefix)
#define CF_CONFIGS_FILE_VERBOSITY "DEBUG"
#define CF_CONFIGS_VERBOSITY "INFO"
#define CF_CONFIGS_RUN_FILE_DISCOVERY true
#define CF_CONFIGS_FLAGFILE ""
#define CF_CONFIGS_FROMENV ""
#define CF_CONFIGS_TRYFROMENV ""
#define CF_CONFIGS_UNDEFOK ""
#define CF_CONFIGS_TAB_COMPLETION_COLUMNS 80
#define CF_CONFIGS_TAB_COMPLETION_WORD ""
#define CF_CONFIGS_CONFIG "phone"
#define CF_CONFIGS_MEMORY_MB 2048
#define CF_CONFIGS_CUSTOM_ACTION_CONFIG ""
#define CF_CONFIGS_CUSTOM_ACTIONS ""

// crosvm default parameters
#define CF_CONFIGS_CROSVM_BINARY HostBinaryPath("crosvm")
#define CF_CONFIGS_SECCOMP_POLICY_DIR GetSeccompPolicyDir()
#define CF_CONFIGS_ENABLE_SANDBOX false

// Qemu default parameters
#define CF_CONFIGS_QEMU_BINARY_DIR "/usr/bin"

// Gem5 default parameters
#define CF_CONFIGS_GEM5_BINARY_DIR HostBinaryPath("gem5")
#define CF_CONFIGS_GEM5_CHECKPOINT_DIR ""
#define CF_CONFIGS_GEM5_DEBUG_FILE ""
#define CF_CONFIGS_GEM5_DEBUG_FLAGS ""

// reporting default parameters
#define CF_CONFIGS_HELP false
#define CF_CONFIGS_HELPFULL false
#define CF_CONFIGS_HELPMATCH ""
#define CF_CONFIGS_HELPON ""
#define CF_CONFIGS_HELPPACKAGE false
#define CF_CONFIGS_HELPSHORT false
#define CF_CONFIGS_HELPXML false
#define CF_CONFIGS_VERSION false

// Boot default parameters
#define CF_CONFIGS_BOOT_SLOT ""
#define CF_CONFIGS_BOOTLOADER ""
#define CF_CONFIGS_DEPRECATED_BOOT_COMPLETED false
#define CF_CONFIGS_ENABLE_BOOTANIMATION true
#define CF_CONFIGS_EXTRA_BOOTCONFIG_ARGS ""
#define CF_CONFIGS_PAUSE_IN_BOOTLOADER false
#define CF_CONFIGS_REBOOT_NOTIFICATION_FD -1

// Security default parameters
#define CF_CONFIGS_GUEST_ENFORCE_SECURITY true
#define CF_CONFIGS_USE_RANDOM_SERIAL false
#define CF_CONFIGS_SERIAL_NUMBER "CUTTLEFISHCVD01"
#define CF_CONFIGS_SECURE_HALS "keymintgatekeeper"
#define CF_CONFIGS_PROTECTED_VM false

// Kernel default parameters
#define CF_CONFIGS_ENABLE_KERNEL_LOG true
#define CF_CONFIGS_KGDB false
#define CF_CONFIGS_GDB_PORT 0
#define CF_CONFIGS_CONSOLE false
#define CF_CONFIGS_EXTRA_KERNEL_CMDLINE ""
#define CF_CONFIGS_INITRAMFS_PATH ""
#define CF_CONFIGS_KERNEL_PATH ""

// Disk default parameters
#define CF_CONFIGS_BLANK_METADATA_IMAGE_MB 16
#define CF_CONFIGS_BLANK_SDCARD_IMAGE_MB 2048
#define CF_CONFIGS_BOOT_IMAGE ""
#define CF_CONFIGS_DATA_IMAGE ""
#define CF_CONFIGS_INIT_BOOT_IMAGE ""
#define CF_CONFIGS_METADATA_IMAGE ""
#define CF_CONFIGS_MISC_IMAGE ""
#define CF_CONFIGS_OTHEROS_ESP_IMAGE ""
#define CF_CONFIGS_OTHEROS_INITRAMFS_PATH ""
#define CF_CONFIGS_OTHEROS_KERNEL_PATH ""
#define CF_CONFIGS_OTHEROS_ROOT_IMAGE ""
#define CF_CONFIGS_SUPER_IMAGE ""
#define CF_CONFIGS_VBMETA_IMAGE ""
#define CF_CONFIGS_VBMETA_SYSTEM_IMAGE ""
#define CF_CONFIGS_VENDOR_BOOT_IMAGE ""

// Policy default parameters
#define CF_CONFIGS_DATA_POLICY "use_existing"
#define CF_CONFIGS_USERDATA_FORMAT "f2fs"
#define CF_CONFIGS_BLANK_DATA_IMAGE_MB 0

// Graphics default parameters
#define CF_CONFIGS_HWCOMPOSER cuttlefish::kHwComposerAuto
#define CF_CONFIGS_GPU_MODE cuttlefish::kGpuModeAuto
#define CF_CONFIGS_RECORD_SCREEN false
#define CF_CONFIGS_GPU_CAPTURE_BINARY ""
#define CF_CONFIGS_ENABLE_GPU_UDMABUF false
#define CF_CONFIGS_ENABLE_GPU_ANGLE false
#define CF_CONFIGS_DISPLAY0 ""
#define CF_CONFIGS_DISPLAY1 ""
#define CF_CONFIGS_DISPLAY2 ""
#define CF_CONFIGS_DISPLAY3 ""

// Graphics display default parameters
#define CF_CONFIGS_DPI 0
#define CF_CONFIGS_REFRESH_RATE_HZ 60
#define CF_CONFIGS_X_RES 0
#define CF_CONFIGS_Y_RES 0

// Camera default parameters
#define CF_CONFIGS_CAMERA_SERVER_PORT 0

// Connectivity default parameters
#define CF_CONFIGS_RIL_DNS "8.8.8.8"
#define CF_CONFIGS_NETSIM false
#define CF_CONFIGS_NETSIM_BT false

// Wifi default parameters
#define CF_CONFIGS_AP_KERNEL_IMAGE \
  DefaultHostArtifactsPath("etc/openwrt/images/kernel_for_openwrt")
#define CF_CONFIGS_AP_ROOTFS_IMAGE \
  DefaultHostArtifactsPath("etc/openwrt/images/openwrt_rootfs")
#define CF_CONFIGS_VHOST_NET false
#define CF_CONFIGS_VHOST_USER_MAC80211_HWSIM ""
#define CF_CONFIGS_WMEDIUMD_CONFIG ""

// Bluetooth default parameters
#define CF_CONFIGS_BLUETOOTH_CONTROLLER_PROPERTIES_FILE \
  "etc/rootcanal/data/controller_properties.json"
#define CF_CONFIGS_BLUETOOTH_DEFAULT_COMMANDS_FILE \
  "etc/rootcanal/data/default_commands"
#define CF_CONFIGS_ROOTCANAL_ATTACH_MODE false
#define CF_CONFIGS_ENABLE_HOST_BLUETOOTH true

// Modem Simulator default parameters
#define CF_CONFIGS_ENABLE_MODEM_SIMULATOR true
#define CF_CONFIGS_MODEM_SIMULATOR_SIM_TYPE 1
#define CF_CONFIGS_MODEM_SIMULATOR_COUNT 1

// Audio default parameters
#define CF_CONFIGS_ENABLE_AUDIO true

// Streaming default parameters
#define CF_CONFIGS_START_WEBRTC false
#define CF_CONFIGS_START_WEBRTC_SIG_SERVER true
#define CF_CONFIGS_WEBRTC_DEVICE_ID(instanceId) \
  "cvd-" + std::to_string(instanceId)
#define CF_CONFIGS_WEBRTC_PUBLIC_IP "0.0.0.0"
#define CF_CONFIGS_WEBRTC_ENABLE_ADB_WEBSOCKET false
#define CF_CONFIGS_SIG_SERVER_HEADERS_FILE ""
#define CF_CONFIGS_VERIFY_SIG_SERVER_CERTIFICATE false
#define CF_CONFIGS_WEBRTC_ASSETS_DIR \
  DefaultHostArtifactsPath("usr/share/webrtc/assets")
#define CF_CONFIGS_WEBRTC_CERTS_DIR \
  DefaultHostArtifactsPath("usr/share/webrtc/certs")
#define CF_CONFIGS_WEBRTC_SIG_SERVER_ADDR ""
#define CF_CONFIGS_WEBRTC_SIG_SERVER_PATH "/register_device"
#define CF_CONFIGS_WEBRTC_SIG_SERVER_PORT 443
#define CF_CONFIGS_WEBRTC_SIG_SERVER_SECURE true
#define CF_CONFIGS_TCP_PORT_RANGE "15550:15558"
#define CF_CONFIGS_UDP_PORT_RANGE "15550:15558"

// Adb default parameters
#define CF_CONFIGS_RUN_ADB_CONNECTOR true
#define CF_CONFIGS_ADB_MODE "vsock_half_tunnel"

// Vehicle default parameters
#define CF_CONFIGS_ENABLE_VEHICLE_HAL_GRPC_SERVER true

// Location default parameters
#define CF_CONFIGS_START_GNSS_PROXY true
#define CF_CONFIGS_FIXED_LOCATION_FILE_PATH ""
#define CF_CONFIGS_GNSS_FILE_PATH ""

// Metrics default parameters
#define CF_CONFIGS_REPORT_ANONYMOUS_USAGE_STATS ""
