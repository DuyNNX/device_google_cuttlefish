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
#pragma once

#include <memory>
#include <set>
#include <string>
#include <vector>

#include "host/libs/config/cuttlefish_config.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/subprocess.h"

namespace cuttlefish {

enum class AdbMode {
  VsockTunnel,
  VsockHalfTunnel,
  NativeVsock,
  Unknown,
};

class AdbFeature : public Feature {
public:
  AdbFeature();

  const std::string& AdbIpAndPort() const;
  void SetAdbIpAndPort(const std::string&);

  const std::set<AdbMode>& AdbModes() const;
  void SetAdbModes(const std::set<std::string>&);

  int HostPort() const;
  void SetHostPort(int);

  bool RunAdbConnector() const;
  void SetRunAdbConnector(bool);

  std::vector<Command> Commands(const CuttlefishConfig::InstanceSpecific&,
                                SharedFD adbd_events_pipe) const;
protected:
  virtual std::unique_ptr<Json::Value> Serialize() override;
  virtual bool Deserialize(const Json::Value&) override;
private:
  bool run_adb_connector_;
  std::string ip_and_port_;
  int host_port_;
  std::set<AdbMode> adb_modes_;
};

} // namespace cuttlefish
