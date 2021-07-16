//
// Copyright (C) 2020 The Android Open Source Project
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

#include <android-base/strings.h>
#include <gflags/gflags.h>
#include <android-base/logging.h>

#include "common/libs/utils/tee_logging.h"
#include "host/commands/metrics/metrics_defs.h"
#include "host/libs/config/cuttlefish_config.h"

#include "host/commands/metrics/proto/cf_metrics_proto.h"
#include "host/commands/metrics/utils.h"
#include "host/commands/metrics/events.h"

using cuttlefish::MetricsExitCodes;

// ATEST_EXTERNAL = 934;
const std::string kLogSourceStr = "WIFI_ASSISTANT";
const int kLogSourceId = 66 ;

namespace cuttlefish {

Clearcut::Clearcut() {}

Clearcut::~Clearcut() {}

int Clearcut::SendEvent(cuttlefish::MetricsEvent::EventType event_type) {
  cuttlefish::CuttlefishLogEvent* event = new cuttlefish::CuttlefishLogEvent();
  // event->set_device_id("tristan muntsinger");
  event->set_device_type(cuttlefish::CuttlefishLogEvent::CUTTLEFISH_DEVICE_TYPE_HOST);
  event->set_device_id(metrics::hostId());
  uint64_t now = metrics::epochTime();
  // event->set_timestamp_ms(now / 1000);
  event->set_session_id("1");
  event->set_cuttlefish_version("v1.0.0");
  auto metrics_event = event->metrics_event();
  metrics_event.set_os_type(metrics::osType());
  metrics_event.set_event_type(event_type);

  {
    LogRequest* log_request = new LogRequest();
    log_request->set_request_time_ms(now / 1000);
    log_request->set_log_source(kLogSourceId);
    log_request->set_log_source_name(kLogSourceStr);
    auto client_info = log_request->client_info();
    client_info.set_client_type(19);

    auto logEvent = log_request->add_log_event();

    std::string protoStr;
    if (!event->SerializeToString(&protoStr)) {
      LOG(ERROR) << "Could not save the proto file! Permission denied";
    }
    logEvent->set_event_time_ms(now / 1000);
    logEvent->set_source_extension(protoStr);
    std::string protoLog;
    if (!log_request->SerializeToString(&protoLog)) {
      LOG(ERROR) << "Could not save the proto file! Permission denied";
    }
    metrics::postReq(protoLog);
  }
  return 0;
}

int Clearcut::SendVMStart() {
  return SendEvent(cuttlefish::MetricsEvent::CUTTLEFISH_EVENT_TYPE_VM_INSTANTIATION);
}

int Clearcut::SendVMStop() {
  return SendEvent(cuttlefish::MetricsEvent::CUTTLEFISH_EVENT_TYPE_VM_STOP);
}

int Clearcut::SendDeviceBoot() {
  return SendEvent(cuttlefish::MetricsEvent::CUTTLEFISH_EVENT_TYPE_DEVICE_BOOT);
}

int Clearcut::SendLockScreen() {
  return SendEvent(cuttlefish::MetricsEvent::CUTTLEFISH_EVENT_TYPE_LOCK_SCREEN_AVAILABLE);
}

}
