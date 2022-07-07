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

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <gflags/gflags.h>

#include "common/libs/utils/tee_logging.h"
#include "host/commands/metrics/metrics_defs.h"
#include "host/libs/config/cuttlefish_config.h"

#include "host/commands/metrics/events.h"
#include "host/commands/metrics/proto/cf_metrics_proto.h"
#include "host/commands/metrics/utils.h"
#include "shared/api_level.h"

using cuttlefish::MetricsExitCodes;

const std::string kLogSourceStr = "CUTTLEFISH_METRICS";
const int kLogSourceId = 1753;

namespace cuttlefish {

Clearcut::Clearcut() {}

Clearcut::~Clearcut() {}

int Clearcut::SendEvent(cuttlefish::CuttlefishLogEvent::DeviceType device_type,
                        cuttlefish::MetricsEvent::EventType event_type) {
  uint64_t now = metrics::epochTime();

  cuttlefish::CuttlefishLogEvent* event = new cuttlefish::CuttlefishLogEvent();
  event->set_device_type(device_type);
  event->set_device_id(metrics::hostId());
  event->set_session_id(metrics::sessionId(now));
  if (metrics::cfVersion() != "") {
    event->set_cuttlefish_version(metrics::cfVersion());
  }

  Timestamp* timestamp = event->mutable_timestamp_ms();
  timestamp->set_seconds(now / 1000);
  timestamp->set_nanos((now % 1000) * 1000000);

  cuttlefish::MetricsEvent* metrics_event = event->mutable_metrics_event();
  metrics_event->set_event_type(event_type);
  metrics_event->set_os_type(metrics::osType());
  metrics_event->set_os_version(metrics::osVersion());
  metrics_event->set_vmm_type(metrics::vmmManager());
  if (metrics::vmmVersion() != "") {
    metrics_event->set_vmm_version(metrics::vmmVersion());
  }
  metrics_event->set_company(metrics::company());
  metrics_event->set_api_level(PRODUCT_SHIPPING_API_LEVEL);

  Timestamp* metrics_timestamp = metrics_event->mutable_event_time_ms();
  metrics_timestamp->set_seconds(now / 1000);
  metrics_timestamp->set_nanos((now % 1000) * 1000000);

  LogRequest* log_request = new LogRequest();
  log_request->set_request_time_ms(now / 1000);
  log_request->set_log_source(kLogSourceId);
  log_request->set_log_source_name(kLogSourceStr);

  // C++ native client type (see clientanalytics.proto)
  ClientInfo* client_info = log_request->mutable_client_info();
  client_info->set_client_type(19);

  std::string protoStr;
  if (!event->SerializeToString(&protoStr)) {
    LOG(ERROR) << "Could not SerializeToString!";
    return 1;
  }
  LogEvent* logEvent = log_request->add_log_event();
  logEvent->set_event_time_ms(now / 1000);
  logEvent->set_source_extension(protoStr);

  std::string protoLog;
  if (!log_request->SerializeToString(&protoLog)) {
    LOG(ERROR) << "Could not SerializeToString!";
    return 1;
  }

  metrics::postReq(protoLog);
  return 0;
}

int Clearcut::SendVMStart(cuttlefish::CuttlefishLogEvent::DeviceType device) {
  return SendEvent(
      device, cuttlefish::MetricsEvent::CUTTLEFISH_EVENT_TYPE_VM_INSTANTIATION);
}

int Clearcut::SendVMStop(cuttlefish::CuttlefishLogEvent::DeviceType device) {
  return SendEvent(device,
                   cuttlefish::MetricsEvent::CUTTLEFISH_EVENT_TYPE_VM_STOP);
}

int Clearcut::SendDeviceBoot(
    cuttlefish::CuttlefishLogEvent::DeviceType device) {
  return SendEvent(device,
                   cuttlefish::MetricsEvent::CUTTLEFISH_EVENT_TYPE_DEVICE_BOOT);
}

int Clearcut::SendLockScreen(
    cuttlefish::CuttlefishLogEvent::DeviceType device) {
  return SendEvent(
      device,
      cuttlefish::MetricsEvent::CUTTLEFISH_EVENT_TYPE_LOCK_SCREEN_AVAILABLE);
}

}  // namespace cuttlefish
