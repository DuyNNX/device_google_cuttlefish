/*
 * Copyright (C) 2019 The Android Open Source Project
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

#include "host/libs/vm_manager/vm_manager.h"

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/subprocess.h"

namespace cuttlefish {
namespace vm_manager {

// Starts a guest VM with crosvm. It requires the host package to support the
// qemu-cli capability (for network only).
class CrosvmManager : public VmManager {
 public:
  static std::string name();
  CrosvmManager() = default;
  virtual ~CrosvmManager() = default;

  bool IsSupported() override;
  std::vector<std::string> ConfigureGpuMode(const std::string&) override;
  std::vector<std::string> ConfigureBootDevices() override;

  std::vector<cuttlefish::Command> StartCommands(
      const CuttlefishConfig& config,
      const std::string& kernel_cmdline) override;
 private:
  int serial_num_ = 1;
  int hvc_num_ = 1;
  void AddHvcSink(Command* cmd);
  void AddSerialSink(Command* cmd);
  void AddHvcConsole(Command* cmd, const std::string& output);
  void AddSerialConsoleRO(Command* cmd, const std::string& output);
  void AddSerialConsole(Command* cmd, const std::string& output,
                        const std::string& input);
  void AddHvcRO(Command* cmd, const std::string& output);
  void AddHvc(Command* cmd, const std::string& output,
              const std::string& input);
  // This is deprecated and should be removed in the future
  void AddSerial(Command* cmd, const std::string& output,
                 const std::string& input);
};

} // namespace vm_manager
} // namespace cuttlefish

