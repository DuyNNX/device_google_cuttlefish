/*
 * Copyright (C) 2021 The Android Open Source Project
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
#include "host/libs/config/feature_adb.h"

#include <set>
#include <string>
#include <vector>

#include <android-base/logging.h>
#include <json/json.h>

#include "host/libs/config/known_paths.h"
#include "host/libs/utils/subprocess.h"

namespace cuttlefish {

AdbFeature::AdbFeature() : Feature("adb") {
}

const std::string& AdbFeature::AdbIpAndPort() const {
  return ip_and_port_;
}

void AdbFeature::SetAdbIpAndPort(const std::string& ip_and_port) {
  ip_and_port_ = ip_and_port;
}

const std::set<AdbMode>& AdbFeature::AdbModes() const {
  return adb_modes_;
}

static AdbMode StringToAdbMode(std::string mode) {
  std::transform(mode.begin(), mode.end(), mode.begin(), ::tolower);
  if (mode == "vsock_tunnel") {
    return AdbMode::VsockTunnel;
  } else if (mode == "vsock_half_tunnel") {
    return AdbMode::VsockHalfTunnel;
  } else if (mode == "native_vsock") {
    return AdbMode::NativeVsock;
  } else {
    return AdbMode::Unknown;
  }
}

void AdbFeature::SetAdbModes(const std::vector<std::string>& mode_strs) {
  std::set<AdbMode> modes;
  for (const std::string& mode_str : mode_strs) {
    modes.insert(StringToAdbMode(mode_str));
  }
  adb_modes_ = modes;
}

int AdbFeature::HostPort() const {
  return host_port_;
}

void AdbFeature::SetHostPort(int host_port) {
  host_port_ = host_port;
}

bool AdbFeature::RunAdbConnector() const {
  return run_adb_connector_;
}

void AdbFeature::SetRunAdbConnector(bool run_adb_connector) {
  run_adb_connector_ = run_adb_connector;
}

static std::string AdbModeToString(AdbMode mode) {
  if (mode == AdbMode::VsockTunnel) {
    return "vsock_tunnel";
  } else if (mode == AdbMode::VsockHalfTunnel) {
    return "vsock_half_tunnel";
  } else if (mode == AdbMode::NativeVsock) {
    return "native_vsock";
  } else {
    return "unknown";
  }
}

static Json::Value ModesAsJson(const std::set<AdbMode>& modes) {
  Json::Value mode_json_obj(Json::arrayValue);
  for (const auto& mode : modes) {
    mode_json_obj.append(AdbModeToString(mode));
  }
  (*dictionary_)[kAdbMode] = mode_json_obj;
}

static const char* kAdbIPAndPort = "adb_ip_and_port";
static const char* kAdbMode = "adb_mode";
static const char* kHostPort = "host_port";
static const char* kRunAdbConnector = "run_adb_connector";

std::unique_ptr<Json::Value> AdbFeature::Serialize() {
  Json::Value json;
  json[kAdbIPAndPort] = ip_and_port_;
  json[kHostPort] = host_port_;
  json[kRunAdbConnector] = run_adb_connector_;
  json[kAdbMode] = ModesAsJson(adb_modes_);
  return std::make_unique(json);
}

static std::vector<std::string> ModesFromJson(const Json::Value& json) {
  std::vector<AdbMode> args_set;
  for (auto& mode : (*dictionary_)[kAdbMode]) {
    args_set.insert(stringToAdbMode(mode.asString()));
  }
  return args_set;
}

bool AdbFeature::Deserialize(const Json::Value& json) {
  if (!json.isMember(kAdbIPAndPort)) {
    LOG(ERROR) << kAdbIPAndPort << " was missing";
    return false;
  }
  SetAdbIpAndPort(json[kAdbIPAndPort].asString());

  if (!json.isMember(kHostPort)) {
    LOG(ERROR) << kHostPort << " was missing";
    return false;
  }
  SetHostPort(json[kHostPort].asInt());

  if (!json.isMember(kRunAdbConnector)) {
    LOG(ERROR) << kRunAdbConnector << " was missing";
    return false;
  }
  SetRunAdbConnector(json[kRunAdbConnector].asBool());

  if (!json.isMember(kAdbMode)) {
    LOG(ERROR) << kAdbMode << " was missing";
    return false;
  }
  SetAdbModes(ModesFromJson(json[kAdbMode]));
}

static std::string GetAdbConnectorTcpArg(const CuttlefishConfig& config) {
  auto instance = config.ForDefaultInstance();
  return std::string{"0.0.0.0:"} + std::to_string(instance.host_port());
}

static std::string GetAdbConnectorVsockArg(const CuttlefishConfig& config) {
  auto instance = config.ForDefaultInstance();
  return std::string{"vsock:"} + std::to_string(instance.vsock_guest_cid()) +
         std::string{":5555"};
}

static std::optional<Command> AdbConnector(const AdbFeature& feature, int cid) {
  if (!feature.RunAdbConnector()) {
    return {};
  }

  Command adb_connector(AdbConnectorBinary());
  std::set<std::string> addresses;

  const auto& modes = feature.AdbModes();
  bool vsock_tunnel = modes.count(AdbMode::VsockTunnel) > 0;
  bool vsock_half_tunnel = modes.count(AdbMode::VsockHalfTunnel) > 0;
  bool native_vsock = modes.count(AdbMode::NativeVsock) > 0;

  if (vsock_tunnel || vsock_half_tunnel) {
    auto port = std::to_string(instance.HostPort());
    addresses.insert(std::string{"0.0.0.0:"} + port);
  }
  if (native_vsock) {
    auto cid_str = std::to_string(cid);
    auto addr = std::string{"vsock:"} + cid_str + std::string{":5555"};
    addresses.insert(cid_str);
  }

  if (addresses.size() > 0) {
    std::string address_arg = "--addresses=";
    for (auto& arg : addresses) {
      address_arg += arg + ",";
    }
    address_arg.pop_back();
    adb_connector.AddParameter(address_arg);
    return adb_connector;
  }
  return {};
}

std::vector<Command> AdbVsockProxy(
    const AdbFeature& config, int cid, SharedFD adbd_events_pipe) {
  std::vector<Command> commands;
  const auto& modes = feature.AdbModes();
  if (modes.count(AdbMode::VsockTunnel) > 0) {
    Command adb_tunnel(SocketVsockProxyBinary());
    adb_tunnel.AddParameter("-adbd_events_fd=", adbd_events_pipe);
    /**
     * This socket_vsock_proxy (a.k.a. sv proxy) runs on the host. It assumes that
     * another sv proxy runs inside the guest. see: shared/config/init.vendor.rc
     * The sv proxy in the guest exposes vsock:cid:6520 across the cuttlefish instances
     * in multi-tenancy. cid is different per instance.
     *
     * This host sv proxy should cooperate with the guest sv proxy. Thus, one end of
     * the tunnel is vsock:cid:6520 regardless of instance number. Another end faces
     * the host adb daemon via tcp. Thus, the server type is tcp here. The tcp port
     * differs from instance to instance, and is instance.host_port()
     *
     */)
    adb_tunnel.AddParameter("--server=tcp");
    adb_tunnel.AddParameter("--vsock_port=6520");
    adb_tunnel.AddParameter("--tcp_port=", feature.HostPort());
    adb_tunnel.AddParameter("--vsock_cid=", cid);
    commands.emplace_back(std::move(adb_tunnel));
  }
  if (modes.count(AdbMode::VsockHalfTunnel)) {
    Command adb_tunnel(SocketVsockProxyBinary());
    adb_tunnel.AddParameter("-adbd_events_fd=", adbd_events_pipe);
    /*
     * This socket_vsock_proxy (a.k.a. sv proxy) runs on the host, and cooperates with
     * the adbd inside the guest. See this file:
     *  shared/device.mk, especially the line says "persist.adb.tcp.port="
     *
     * The guest adbd is listening on vsock:cid:5555 across cuttlefish instances.
     * Sv proxy faces the host adb daemon via tcp. The server type should be therefore
     * tcp, and the port should differ from instance to instance and be equal to
     * instance.host_port()
     */
    adb_tunnel.AddParameter("--server=tcp");
    adb_tunnel.AddParameter("--vsock_port=", 5555);
    adb_tunnel.AddParameter("--tcp_port=", feature.HostPort());
    adb_tunnel.AddParameter("--vsock_cid=", cid());
    commands.emplace_back(std::move(adb_tunnel));
  }
  return commands;
}

std::vector<Command> AdbFeature::Commands(
    const CuttlefishConfig::InstanceSpecific& instance,
    SharedFD adbd_events_pipe) {
  std::vector<Command> commands =
      AdbVsockProxy(*this, instance.vsock_guest_cid(), adbd_events_pipe);

  auto adb_connector = AdbConnector(*this, instance.vsock_guest_cid());
  if (adb_connector) {
    commands.push_back(std::move(*adb_connector));
  }

  return commands;
}

} // namespace cuttlefish
