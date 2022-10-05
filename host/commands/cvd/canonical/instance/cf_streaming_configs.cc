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
#include "cf_configs_constants.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
std::map<std::string, Json::ValueType> streamingKeyMap = {
    {"start", Json::ValueType::booleanValue},
    {"start_sig_server", Json::ValueType::booleanValue},
    {"device_id", Json::ValueType::stringValue},
    {"public_ip", Json::ValueType::stringValue},
    {"enable_adb_websocket", Json::ValueType::booleanValue},
    {"sig_server_headers_file", Json::ValueType::stringValue},
    {"verify_sig_server_certificate", Json::ValueType::booleanValue},
    {"assets_dir", Json::ValueType::stringValue},
    {"certs_dir", Json::ValueType::stringValue},
    {"sig_server_addr", Json::ValueType::stringValue},
    {"sig_server_path", Json::ValueType::stringValue},
    {"sig_server_port", Json::ValueType::intValue},
    {"sig_server_secure", Json::ValueType::booleanValue},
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
  JSON_PARSE_BOOL(configs, root, start);
  JSON_PARSE_BOOL(configs, root, start_sig_server);
  JSON_PARSE_STRING(configs, root, device_id);
  JSON_PARSE_STRING(configs, root, public_ip);
  JSON_PARSE_BOOL(configs, root, enable_adb_websocket);
  JSON_PARSE_STRING(configs, root, sig_server_headers_file);
  JSON_PARSE_BOOL(configs, root, verify_sig_server_certificate);
  JSON_PARSE_STRING(configs, root, assets_dir);
  JSON_PARSE_STRING(configs, root, certs_dir);
  JSON_PARSE_STRING(configs, root, sig_server_addr);
  JSON_PARSE_STRING(configs, root, sig_server_path);
  JSON_PARSE_INT(configs, root, sig_server_port);
  JSON_PARSE_BOOL(configs, root, sig_server_secure);
  JSON_PARSE_STRING(configs, root, tcp_port_range);
  JSON_PARSE_STRING(configs, root, udp_port_range);
  return true;
}

void InitDefaultsStreamingConfigs(
    StreamingConfigs<std::string, int, bool>& configs, int instanceId) {
  configs.start = CF_DEFAULTS_START_WEBRTC;
  configs.start_sig_server = CF_DEFAULTS_START_WEBRTC_SIG_SERVER;
  configs.device_id = CF_DEFAULTS_WEBRTC_DEVICE_ID_CALC(instanceId);
  configs.public_ip = CF_DEFAULTS_WEBRTC_PUBLIC_IP;
  configs.enable_adb_websocket = CF_DEFAULTS_WEBRTC_ENABLE_ADB_WEBSOCKET;
  configs.sig_server_headers_file = CF_DEFAULTS_SIG_SERVER_HEADERS_FILE;
  configs.verify_sig_server_certificate =
      CF_DEFAULTS_VERIFY_SIG_SERVER_CERTIFICATE;
  configs.assets_dir = CF_DEFAULTS_WEBRTC_ASSETS_DIR;
  configs.certs_dir = CF_DEFAULTS_WEBRTC_CERTS_DIR;
  configs.sig_server_addr = CF_DEFAULTS_WEBRTC_SIG_SERVER_ADDR;
  configs.sig_server_path = CF_DEFAULTS_WEBRTC_SIG_SERVER_PATH;
  configs.sig_server_port = CF_DEFAULTS_WEBRTC_SIG_SERVER_PORT;
  configs.sig_server_secure = CF_DEFAULTS_WEBRTC_SIG_SERVER_SECURE;
  configs.tcp_port_range = CF_DEFAULTS_TCP_PORT_RANGE;
  configs.udp_port_range = CF_DEFAULTS_UDP_PORT_RANGE;
}
bool ValidateStreamingConfigs(
    const StreamingConfigs<std::string, int, bool>& configs) {
  return true;
}

}  // namespace cuttlefish