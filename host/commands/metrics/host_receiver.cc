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

#include "host_receiver.h"

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <curl/curl.h>
#include <gflags/gflags.h>
#include <json/json.h>

#include "common/libs/utils/tee_logging.h"
#include "host/commands/metrics/events.h"
#include "host/commands/metrics/guest_receiver.h"
#include "host/commands/metrics/metrics_defs.h"
#include "host/commands/metrics/proto/cf_metrics_proto.h"
#include "host/libs/config/cuttlefish_config.h"

#include <sys/utsname.h>

#include <net/if.h>
#include <netinet/in.h>
#include <string.h>
#include <sys/ioctl.h>

#include "host/libs/vm_manager/crosvm_manager.h"
#include "host/libs/vm_manager/qemu_manager.h"

#include <sys/time.h>
#include <chrono>
#include <ctime>
#include <iostream>

using cuttlefish::MetricsExitCodes;

#include "host/libs/metrics/metrics_receiver.h"
#include "host/libs/msg_queue/msg_queue.h"

namespace cuttlefish {

#define MAX_MSG_SIZE 200

typedef struct msg_buffer {
  long mesg_type;
  char mesg_text[MAX_MSG_SIZE];
} msg_buffer;

MetricsHostReceiver::MetricsHostReceiver(
    const cuttlefish::CuttlefishConfig& config)
    : config_(config) {}

MetricsHostReceiver::~MetricsHostReceiver() {}

void MetricsHostReceiver::ServerLoop() {
  auto msg_queue = cuttlefish::SysVMessageQueue::Create("cuttlefish_ipc", 'a');
  if (msg_queue == NULL) {
    LOG(FATAL) << "MetricsHostReceiver couldn't create cuttlefish_ipc";
  }

  struct msg_buffer msg;
  while (1) {
    int rc = msg_queue->Receive(&msg, MAX_MSG_SIZE, 1, true);
    if (rc == -1) {
      LOG(FATAL) << "MetricsHostReceiver couldn't receive any messages";
    }
    std::string text(msg.mesg_text);
    if (text == "VMStart") {
      Clearcut::SendVMStart(
          cuttlefish::CuttlefishLogEvent::CUTTLEFISH_DEVICE_TYPE_HOST);
    } else if (text == "VMStop") {
      Clearcut::SendVMStop(
          cuttlefish::CuttlefishLogEvent::CUTTLEFISH_DEVICE_TYPE_HOST);
    } else if (text == "DeviceBoot") {
      Clearcut::SendDeviceBoot(
          cuttlefish::CuttlefishLogEvent::CUTTLEFISH_DEVICE_TYPE_HOST);
    } else if (text == "LockScreen") {
      Clearcut::SendLockScreen(
          cuttlefish::CuttlefishLogEvent::CUTTLEFISH_DEVICE_TYPE_HOST);
    }
    sleep(1);
  }
}

void MetricsHostReceiver::Join() { thread_.join(); }

bool MetricsHostReceiver::Initialize() {
  if (!config_.enable_metrics()) {
    LOG(ERROR) << "metrics not enabled";
    return false;
  }
  thread_ = std::thread(&MetricsHostReceiver::ServerLoop, this);
  return true;
}

}  // namespace cuttlefish
