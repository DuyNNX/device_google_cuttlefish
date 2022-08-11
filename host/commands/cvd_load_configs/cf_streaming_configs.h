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

template <typename T_string, typename T_int, typename T_bool>
struct StreamingConfigs {
  T_bool start_webrtc;
  T_bool start_webrtc_sig_server;
  T_string webrtc_device_id;
  T_string webrtc_public_ip;
  T_bool webrtc_enable_adb_websocket;
  T_string sig_server_headers_file;
  T_bool verify_sig_server_certificate;
  T_string webrtc_assets_dir;
  T_string webrtc_certs_dir;
  T_string webrtc_sig_server_addr;
  T_string webrtc_sig_server_path;
  T_int webrtc_sig_server_port;
  T_bool webrtc_sig_server_secure;
  T_string tcp_port_range;
  T_string udp_port_range;
};

bool ValidateStreamingConfigs(
    const StreamingConfigs<std::string, int, bool>& configs);
void InitDefaultsStreamingConfigs(
    StreamingConfigs<std::string, int, bool>& configs, int instanceId);
bool ParseStreamingConfigs(const Json::Value& root,
                           StreamingConfigs<std::string, int, bool>& configs);
bool ValidateJsonStreamingConfigs(const Json::Value& root);

};  // namespace cuttlefish
