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
#include <curl/curl.h>
#include <json/json.h>

#include "common/libs/utils/tee_logging.h"
#include "host/commands/metrics/metrics_defs.h"
#include "host/commands/metrics/host_receiver.h"
#include "host/commands/metrics/guest_receiver.h"
#include "host/commands/metrics/events.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/commands/metrics/proto/cf_metrics_proto.h"

#include <sys/utsname.h>

#include <sys/ioctl.h>
#include <net/if.h>
#include <netinet/in.h>
#include <string.h>

#include "host/libs/vm_manager/crosvm_manager.h"
#include "host/libs/vm_manager/qemu_manager.h"

#include <chrono>
#include <iostream>
#include <sys/time.h>
#include <ctime>

using std::cout;
using std::endl;
using std::chrono::duration_cast;
using std::chrono::milliseconds;
using std::chrono::seconds;
using std::chrono::system_clock;

using cuttlefish::MetricsExitCodes;

#include "host/libs/metrics/metrics_receiver.h"
#include "host/libs/msg_queue/msg_queue.h"

// auto dictionary_ = new Json::Value();

// void RecordFlags() {
//   std::vector<gflags::CommandLineFlagInfo> all_flags;
//   GetAllFlags(&all_flags);
//   Json::Value flags_json(Json::arrayValue);
//   for (const auto& flag : all_flags) {
//     Json::Value flag_json;
//     flag_json["name"] = flag.name;
//     flag_json["type"] = flag.type;
//     flag_json["description"] = flag.description;
//     flag_json["current_value"] = flag.current_value;
//     flag_json["default_value"] = flag.default_value;
//     flag_json["filename"] = flag.filename;
//     flag_json["has_validator_fn"] = flag.has_validator_fn;
//     flag_json["is_default"] = flag.is_default;
//     flags_json.append(flag_json);
//   }
//   (*dictionary_)["flags"] = flags_json;
// }

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  auto config = cuttlefish::CuttlefishConfig::Get();

  CHECK(config) << "Could not open cuttlefish config";

  auto instance = config->ForDefaultInstance();
  auto metrics_log_path = instance.PerInstancePath("metrics.log");

  if (config->run_as_daemon()) {
    android::base::SetLogger(
        cuttlefish::LogToFiles({metrics_log_path, instance.launcher_log_path()}));
  } else {
    android::base::SetLogger(
        cuttlefish::LogToStderrAndFiles(
            {metrics_log_path, instance.launcher_log_path()}));
  }

  if (config->enable_metrics() != cuttlefish::CuttlefishConfig::kYes) {
    LOG(ERROR) << "metrics not enabled, but metrics were launched.";
    return cuttlefish::MetricsExitCodes::kInvalidHostConfiguration;
  }

  auto host_receiver = new cuttlefish::MetricsHostReceiver(*config);
  if (!host_receiver->Initialize()) {
    LOG(ERROR) << "metrics host_receiver failed to init";
    return cuttlefish::MetricsExitCodes::kMetricsError;
  }

  auto guest_receiver = new cuttlefish::MetricsGuestReceiver(*config, instance);
  if (!guest_receiver->Initialize()) {
    LOG(ERROR) << "metrics guest_receiver failed to init";
    return cuttlefish::MetricsExitCodes::kMetricsError;
  }

  host_receiver->Join();
  guest_receiver->Join();
  return cuttlefish::MetricsExitCodes::kMetricsError;
}
