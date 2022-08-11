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
#include "cf_streaming_configs.h"
#include "cf_configs_common.h"

namespace cuttlefish {
std::map<std::string, Json::ValueType> streamingKeyMap = {
    {"start_webrtc", Json::ValueType::booleanValue},
    {"start_webrtc_sig_server", Json::ValueType::booleanValue},
    {"webrtc_device_id", Json::ValueType::stringValue},
    {"webrtc_public_ip", Json::ValueType::stringValue},
    {"webrtc_enable_adb_websocket", Json::ValueType::booleanValue},
    {"sig_server_headers_file", Json::ValueType::stringValue},
    {"verify_sig_server_certificate", Json::ValueType::booleanValue},
    {"webrtc_assets_dir", Json::ValueType::stringValue},
    {"webrtc_certs_dir", Json::ValueType::stringValue},
    {"webrtc_sig_server_addr", Json::ValueType::stringValue},
    {"webrtc_sig_server_path", Json::ValueType::stringValue},
    {"webrtc_sig_server_port", Json::ValueType::intValue},
    {"webrtc_sig_server_secure", Json::ValueType::booleanValue},
    {"tcp_port_range", Json::ValueType::stringValue},
    {"udp_port_range", Json::ValueType::stringValue}};
bool ValidateJsonStreamingConfigs(const Json::Value& root) {
  if (!validateTypo(root, streamingKeyMap)) {
    return false;
  }
  return true;
}
bool ParseStreamingConfigs(const Json::Value& root,
                           StreamingConfigs<std::string, int, bool>& configs) {
  JSON_PARSE_BOOL(configs, root, start_webrtc);
  JSON_PARSE_BOOL(configs, root, start_webrtc_sig_server);
  JSON_PARSE_STRING(configs, root, webrtc_device_id);
  JSON_PARSE_STRING(configs, root, webrtc_public_ip);
  JSON_PARSE_BOOL(configs, root, webrtc_enable_adb_websocket);
  JSON_PARSE_STRING(configs, root, sig_server_headers_file);
  JSON_PARSE_BOOL(configs, root, verify_sig_server_certificate);
  JSON_PARSE_STRING(configs, root, webrtc_assets_dir);
  JSON_PARSE_STRING(configs, root, webrtc_certs_dir);
  JSON_PARSE_STRING(configs, root, webrtc_sig_server_addr);
  JSON_PARSE_STRING(configs, root, webrtc_sig_server_path);
  JSON_PARSE_INT(configs, root, webrtc_sig_server_port);
  JSON_PARSE_BOOL(configs, root, webrtc_sig_server_secure);
  JSON_PARSE_STRING(configs, root, tcp_port_range);
  JSON_PARSE_STRING(configs, root, udp_port_range);
  return true;
}

// TODO: implement these getters
std::string GetWebrtcAssetsDir() {
  return "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
         "linux-x86/usr/share/webrtc/assets";
}
std::string GetWebrtcCertsDir() {
  return "/usr/local/google/home/moelsherif/Desktop/cuttlefish/out/host/"
         "linux-x86/usr/share/webrtc/certs";
}
void InitDefaultsStreamingConfigs(
    StreamingConfigs<std::string, int, bool>& configs) {
  configs.start_webrtc = false;
  configs.start_webrtc_sig_server = true;
  configs.webrtc_device_id = "cvd-{num}";
  configs.webrtc_public_ip = "0.0.0.0";
  configs.webrtc_enable_adb_websocket = false;
  configs.sig_server_headers_file = "";
  configs.verify_sig_server_certificate = false;
  configs.webrtc_assets_dir = GetWebrtcAssetsDir();
  configs.webrtc_certs_dir = GetWebrtcCertsDir();
  configs.webrtc_sig_server_addr = "";
  configs.webrtc_sig_server_path = "/register_device";
  configs.webrtc_sig_server_port = 443;
  configs.webrtc_sig_server_secure = true;
  configs.tcp_port_range = "15550:15558";
  configs.udp_port_range = "15550:15558";
}
bool ValidateStreamingConfigs(
    const StreamingConfigs<std::string, int, bool>& configs) {
  return true;
}

}  // namespace cuttlefish