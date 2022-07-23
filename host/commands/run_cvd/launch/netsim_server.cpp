//
// Copyright (C) 2022 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <gflags/gflags.h>
#include "common/libs/utils/files.h"
#include "host/commands/run_cvd/launch/launch.h"

// DECLARE_bool(netsim);
// DECLARE_bool(netsim_bt);

namespace cuttlefish {
namespace {

// NetsimServer launches netsim server with fifos for radio HALs.
//
// netsim -s '{devices:[
//  {serial:"0.0.0.0:5000", chips:[
//    [{kind:"BLUETOOTH", fd_in:10, fd_out:11}]},
//  {serial:"0.0.0.0:5010", chips:[
//    [{kind:"BLUETOOTH", fd_in:14, fd_out:15}]}]}

// Chip and Device classes pass SharedFD fifos between ResultSetup and Commands
// and format the netsim json command line.

class Chip {
 public:
  SharedFD fd_in;
  SharedFD fd_out;

  Chip(std::string kind) : kind_(kind) {}

  // Append the chip information as Json to the command.
  void Append(Command& c) const {
    c.AppendToLastParameter(R"({kind:)", kind_, R"(",fd_in:)", fd_in,
                            ",fd_out:", fd_out, "}");
  }

 private:
  std::string kind_;
};

class Device {
 public:
  Device(std::string serial) : serial_(serial) {}

  void Append(Command& c) const {
    c.AppendToLastParameter(R"({serial:")", serial_, R"(",chips:[)");
    for (auto it = chips.begin(); it != chips.end(); ++it) {
      it->Append(c);
      if (chips.end() - it > 1) {
        c.AppendToLastParameter(",");
      }
    }
    c.AppendToLastParameter("]}");
  }

  std::vector<Chip> chips;

 private:
  std::string serial_;
};

void Append(Command& c, const std::vector<Device>& devices) {
  c.AppendToLastParameter("'{devices:[");
  for (auto it = devices.begin(); it != devices.end(); ++it) {
    it->Append(c);
    if (devices.end() - it > 1) {
      c.AppendToLastParameter(",");
    }
  }
  c.AppendToLastParameter("]}'");
}

class NetsimServer : public CommandSource {
 public:
  INJECT(NetsimServer(const CuttlefishConfig& config,
                      const CuttlefishConfig::InstanceSpecific& instance))
      : config_(config), instance_(instance) {}

  // CommandSource
  Result<std::vector<Command>> Commands() override {
    Command cmd(HostBinaryPath("netsim"));
    cmd.AddParameter("-s=");
    Append(cmd, devices_);
    // Release SharedFDs, they've been duped by Command
    devices_.clear();
    return single_element_emplace(std::move(cmd));
  }

  // SetupFeature
  std::string Name() const override { return "Netsim"; }
  bool Enabled() const override { return instance_.start_netsim(); }

 private:
  std::unordered_set<SetupFeature*> Dependencies() const override { return {}; }

  Result<void> ResultSetup() {
    auto netsim = HostBinaryPath("netsim");
    CF_EXPECT(FileExists(netsim), "Failed to find netsim binary: " << netsim);

    for (const auto& instance : config_.Instances()) {
      Device device(instance.adb_ip_and_port());

      // Add bluetooth chip if enabled
      if (config_.netsim_chip_enabled(CuttlefishConfig::kNetsimBluetoothChip)) {
        Chip chip("BLUETOOTH");
        CF_EXPECT(MakeFifo(instance, "bt_fifo_vm.in", chip.fd_in));
        CF_EXPECT(MakeFifo(instance, "bt_fifo_vm.out", chip.fd_out));
        device.chips.emplace_back(chip);
      }

      // Add other chips if enabled

      devices_.emplace_back(device);
    }
    return {};
  }

  Result<void> MakeFifo(const CuttlefishConfig::InstanceSpecific& instance,
                        const char* relative_path, SharedFD& fd) {
    auto path = instance.PerInstanceInternalPath(relative_path);
    unlink(path.c_str());
    CF_EXPECT(mkfifo(path.c_str(), 0660) == 0,
              "Failed to create fifo for Netsim: " << strerror(errno));

    fd = SharedFD::Open(path, O_RDWR);

    CF_EXPECT(fd->IsOpen(),
              "Failed to open fifo for Netsim: " << fd->StrError());

    return {};
  }

 private:
  std::vector<Device> devices_;
  const CuttlefishConfig& config_;
  const CuttlefishConfig::InstanceSpecific& instance_;
};

}  // namespace

fruit::Component<fruit::Required<const CuttlefishConfig,
                                 const CuttlefishConfig::InstanceSpecific>>
NetsimServerComponent() {
  return fruit::createComponent()
      .addMultibinding<CommandSource, NetsimServer>()
      .addMultibinding<SetupFeature, NetsimServer>();
}

}  // namespace cuttlefish
