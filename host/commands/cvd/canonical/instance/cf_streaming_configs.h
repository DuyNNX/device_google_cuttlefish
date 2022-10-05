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

struct StreamingConfigs {
  bool start;
  bool start_sig_server;
  std::string device_id;
  std::string public_ip;
  bool enable_adb_websocket;
  std::string sig_server_headers_file;
  bool verify_sig_server_certificate;
  std::string assets_dir;
  std::string certs_dir;
  std::string sig_server_addr;
  std::string sig_server_path;
  int sig_server_port;
  bool sig_server_secure;
  std::string tcp_port_range;
  std::string udp_port_range;
};

bool ValidateStreamingConfigs(const StreamingConfigs& configs);
void InitDefaultsStreamingConfigs(StreamingConfigs& configs, int instanceId);
bool ParseStreamingConfigs(const Json::Value& root, StreamingConfigs& configs);
bool ValidateJsonStreamingConfigs(const Json::Value& root);

};  // namespace cuttlefish
