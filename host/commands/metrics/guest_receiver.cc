//
// Copyright (C) 2021 The Android Open Source Project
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

#include "guest_receiver.h"

#include <android-base/strings.h>
#include <gflags/gflags.h>
#include <android-base/logging.h>

#include "common/libs/utils/tee_logging.h"
#include "host/commands/metrics/metrics_defs.h"
#include "host/libs/config/cuttlefish_config.h"

using cuttlefish::MetricsExitCodes;

#define MAX_MSG_SIZE 200

namespace cuttlefish {

// MetricsGuestReceiver::MetricsGuestReceiver() {}
MetricsGuestReceiver::MetricsGuestReceiver(const cuttlefish::CuttlefishConfig& config,
  const CuttlefishConfig::InstanceSpecific& instance)
    : config_(config), instance_(instance) {}

MetricsGuestReceiver::~MetricsGuestReceiver() {
}

void MetricsGuestReceiver::ServerLoop() {
  // auto metrics_in = cuttlefish::SharedFD::Dup(fifos_.at(0));
  // if (!metrics_in->IsOpen()) {
  //   LOG(FATAL) << "Error dupping fd " << fifos_.at(0) << ": "
  //              << metrics_in->StrError();
  // }
  // close(fifos_.at(0));

  while (true) {
    char buf[MAX_MSG_SIZE];
    auto read = fifos_.at(0)->Read(buf, sizeof(buf));
    if (read == -1) {
      LOG(ERROR) << "error occurred reading from fifo";
    }
    std::string str(buf);
    LOG(INFO) << "GUEST RECEIVER: " << str;
    if (str == "VIRTUAL_DEVICE_BOOT_STARTED") {
      // device_boot_start_time_usec
    }
  }
}

void MetricsGuestReceiver::Join() {
  thread_.join();
}

bool MetricsGuestReceiver::Initialize() {
  if (!config_.enable_metrics()) {
    LOG(ERROR) << "metrics not enabled";
    return false;
  }
  std::vector<std::string> fifo_paths = {
      instance_.PerInstanceInternalPath("metrics_fifo_vm.in"),
      instance_.PerInstanceInternalPath("metrics_fifo_vm.out"),
  };
  for (const auto& path : fifo_paths) {
    unlink(path.c_str());
    if (mkfifo(path.c_str(), 0660) < 0) {
      LOG(ERROR) << "Could not create " << path;
      return false;
    }
    auto fd = SharedFD::Open(path, O_RDWR);
    if (!fd->IsOpen()) {
      LOG(ERROR) << "Could not open " << path << ": " << fd->StrError();
      return false;
    }
    fifos_.push_back(fd);
  }

  thread_ = std::thread(&MetricsGuestReceiver::ServerLoop, this);
  return true;
}

}  // namespace cuttlefish
