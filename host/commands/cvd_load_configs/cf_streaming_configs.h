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
#include <json/json.h>
#include <string>

namespace cuttlefish {

typedef struct _StreamingConfigs {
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
} StreamingConfigs;

bool ValidateJsonStreamingConfigs(const Json::Value& root);
bool ParseStreamingConfigs(const Json::Value& root, StreamingConfigs& configs);
bool ValidateStreamingConfigs(const StreamingConfigs& configs);

};  // namespace cuttlefish
