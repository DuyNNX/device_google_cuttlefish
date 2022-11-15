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
#include <android-base/logging.h>

#include "host/commands/assemble_cvd/flags_defaults.h"
#include "host/commands/cvd/parser/cf_configs_common.h"
#include "host/libs/config/cuttlefish_config.h"

#include "host/commands/cvd/parser/instance/cf_streaming_configs.h"

namespace cuttlefish {

static std::map<std::string, Json::ValueType> kStreamingKeyMap = {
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

Result<void> ValidateStreamingConfigs(const Json::Value& root) {
  CF_EXPECT(ValidateTypo(root, kStreamingKeyMap),
            "ValidateStreamingConfigs ValidateTypo fail");
  return {};
}

void InitStreamingConfigs(Json::Value& instances) {
  InitBoolConfig(instances, "streaming", "start", CF_DEFAULTS_START_WEBRTC);
  InitBoolConfig(instances, "streaming", "start_sig_server",
                 CF_DEFAULTS_START_WEBRTC_SIG_SERVER);
  InitStringConfig(instances, "streaming", "device_id",
                   CF_DEFAULTS_WEBRTC_DEVICE_ID);
  InitStringConfig(instances, "streaming", "public_ip",
                   CF_DEFAULTS_WEBRTC_PUBLIC_IP);
  InitBoolConfig(instances, "streaming", "enable_adb_websocket",
                 CF_DEFAULTS_WEBRTC_ENABLE_ADB_WEBSOCKET);
  InitStringConfig(instances, "streaming", "sig_server_headers_file",
                   CF_DEFAULTS_SIG_SERVER_HEADERS_FILE);
  InitBoolConfig(instances, "streaming", "verify_sig_server_certificate",
                 CF_DEFAULTS_VERIFY_SIG_SERVER_CERTIFICATE);
  InitStringConfig(instances, "streaming", "assets_dir",
                   CF_DEFAULTS_WEBRTC_ASSETS_DIR);
  InitStringConfig(instances, "streaming", "certs_dir",
                   CF_DEFAULTS_WEBRTC_CERTS_DIR);
}

std::vector<std::string> GenerateStreamingFlags(const Json::Value& instances) {
  std::vector<std::string> result;
  result.emplace_back(
      GenerateBoolGflag(instances, "start_webrtc", "streaming", "start"));
  result.emplace_back(GenerateBoolGflag(instances, "start_webrtc_sig_server",
                                        "streaming", "start_sig_server"));
  result.emplace_back(GenerateStrGflag(instances, "webrtc_device_id",
                                       "streaming", "device_id"));
  result.emplace_back(GenerateStrGflag(instances, "webrtc_public_ip",
                                       "streaming", "public_ip"));
  result.emplace_back(GenerateBoolGflag(instances,
                                        "webrtc_enable_adb_websocket",
                                        "streaming", "enable_adb_websocket"));
  result.emplace_back(GenerateStrGflag(instances, "sig_server_headers_file",
                                       "streaming", "sig_server_headers_file"));
  result.emplace_back(
      GenerateBoolGflag(instances, "verify_sig_server_certificate", "streaming",
                        "verify_sig_server_certificate"));
  result.emplace_back(GenerateStrGflag(instances, "webrtc_assets_dir",
                                       "streaming", "assets_dir"));
  result.emplace_back(GenerateStrGflag(instances, "webrtc_certs_dir",
                                       "streaming", "certs_dir"));

  return result;
}

}  // namespace cuttlefish
