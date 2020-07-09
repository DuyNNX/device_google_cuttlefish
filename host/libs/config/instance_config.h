/*
 * Copyright (C) 2018 The Android Open Source Project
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

namespace Json {
class Value;
}

namespace cuttlefish {

class CuttlefishConfig;

class InstanceSpecific {
  const CuttlefishConfig* config_;
  std::string id_;
  friend class CuttlefishConfig;

  InstanceSpecific(const CuttlefishConfig* config, const std::string& id)
      : config_(config), id_(id) {}

  Json::Value* Dictionary();
  const Json::Value* Dictionary() const;
public:
  std::string serial_number() const;
  // If any of the following port numbers is 0, the relevant service is not
  // running on the guest.

  // Port number to connect to vnc server on the host
  int vnc_server_port() const;
  // Port number to connect to the tombstone receiver on the host
  int tombstone_receiver_port() const;
  // Port number to connect to the logcat receiver on the host
  int logcat_port() const;
  // Port number to connect to the config server on the host
  int config_server_port() const;
  // Port number to connect to the keyboard server on the host. (Only
  // operational if QEMU is the vmm.)
  int keyboard_server_port() const;
  // Port number to connect to the touch server on the host. (Only
  // operational if QEMU is the vmm.)
  int touch_server_port() const;
  // Port number to connect to the frame server on the host. (Only
  // operational if using swiftshader as the GPU.)
  int frames_server_port() const;
  // Port number to connect to the adb server on the host
  int host_port() const;
  // Port number to connect to the tpm server on the host
  int tpm_port() const;
  // Port number to connect to the keymaster server on the host
  int keymaster_vsock_port() const;
  std::string adb_ip_and_port() const;
  std::string adb_device_name() const;
  std::string device_title() const;
  std::string mobile_bridge_name() const;
  std::string mobile_tap_name() const;
  std::string wifi_tap_name() const;
  int vsock_guest_cid() const;
  std::string uuid() const;
  std::string instance_name() const;
  std::vector<std::string> virtual_disk_paths() const;

  // Returns the path to a file with the given name in the instance directory..
  std::string PerInstancePath(const char* file_name) const;
  std::string PerInstanceInternalPath(const char* file_name) const;

  std::string instance_dir() const;

  std::string instance_internal_dir() const;

  std::string touch_socket_path() const;
  std::string keyboard_socket_path() const;
  std::string frames_socket_path() const;

  std::string access_kregistry_path() const;

  std::string pstore_path() const;

  std::string console_path() const;

  std::string logcat_path() const;

  std::string kernel_log_pipe_name() const;

  std::string console_pipe_name() const;

  std::string launcher_log_path() const;

  std::string launcher_monitor_socket_path() const;

  std::string sdcard_path() const;

  // The device id the webrtc process should use to register with the
  // signaling server
  std::string webrtc_device_id() const;

  // Whether this instance should start the webrtc signaling server
  bool start_webrtc_sig_server() const;

  // Wifi MAC address inside the guest
  std::array<unsigned char, 6> wifi_mac_address() const;
};

  // A view into an existing CuttlefishConfig object for a particular instance.
class MutableInstanceSpecific {
  CuttlefishConfig* config_;
  std::string id_;
  friend class CuttlefishConfig;

  MutableInstanceSpecific(CuttlefishConfig* config, const std::string& id)
      : config_(config), id_(id) {}

  Json::Value* Dictionary();
public:
  void set_serial_number(const std::string& serial_number);
  void set_vnc_server_port(int vnc_server_port);
  void set_tombstone_receiver_port(int tombstone_receiver_port);
  void set_logcat_port(int logcat_port);
  void set_config_server_port(int config_server_port);
  void set_frames_server_port(int config_server_port);
  void set_touch_server_port(int config_server_port);
  void set_keyboard_server_port(int config_server_port);
  void set_keymaster_vsock_port(int keymaster_vsock_port);
  void set_host_port(int host_port);
  void set_tpm_port(int tpm_port);
  void set_adb_ip_and_port(const std::string& ip_port);
  void set_device_title(const std::string& title);
  void set_mobile_bridge_name(const std::string& mobile_bridge_name);
  void set_mobile_tap_name(const std::string& mobile_tap_name);
  void set_wifi_tap_name(const std::string& wifi_tap_name);
  void set_vsock_guest_cid(int vsock_guest_cid);
  void set_uuid(const std::string& uuid);
  void set_instance_dir(const std::string& instance_dir);
  void set_virtual_disk_paths(const std::vector<std::string>& disk_paths);
  void set_webrtc_device_id(const std::string& id);
  void set_start_webrtc_signaling_server(bool start);
  // Wifi MAC address inside the guest
  void set_wifi_mac_address(const std::array<unsigned char, 6>&);
};

} // namespace cuttlefish

