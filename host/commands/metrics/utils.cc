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
#include <curl/curl.h>
#include <gflags/gflags.h>
#include <json/json.h>

#include "common/libs/utils/tee_logging.h"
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

using std::cout;
using std::endl;
using std::chrono::duration_cast;
using std::chrono::milliseconds;
using std::chrono::seconds;
using std::chrono::system_clock;

using cuttlefish::MetricsExitCodes;

namespace metrics {

static size_t hashing(const std::string& input) {
  const std::hash<std::string> hasher;
  return hasher(input);
}

cuttlefish::MetricsEvent::OsType osType() {
  struct utsname buf;
  if (uname(&buf) != 0) {
    LOG(ERROR) << "uname != 0";
    return cuttlefish::MetricsEvent::CUTTLEFISH_OS_TYPE_UNSPECIFIED;
  }
  std::string sysname(buf.sysname);
  std::string machine(buf.machine);

  if (sysname != "Linux") {
    return cuttlefish::MetricsEvent::CUTTLEFISH_OS_TYPE_UNSPECIFIED;
  }
  if (machine == "x86_64") {
    return cuttlefish::MetricsEvent::CUTTLEFISH_OS_TYPE_LINUX_X86_64;
  }
  if (machine == "x86") {
    return cuttlefish::MetricsEvent::CUTTLEFISH_OS_TYPE_LINUX_X86;
  }
  if (machine == "aarch64" || machine == "arm64") {
    return cuttlefish::MetricsEvent::CUTTLEFISH_OS_TYPE_LINUX_AARCH64;
  }
  if (machine[0] == 'a') {
    return cuttlefish::MetricsEvent::CUTTLEFISH_OS_TYPE_LINUX_AARCH32;
  }
  return cuttlefish::MetricsEvent::CUTTLEFISH_OS_TYPE_UNSPECIFIED;
}

std::string sessionId(uint64_t now) {
  return std::to_string(hashing(std::to_string(now)));
}

std::string cfVersion() {
  // TODO: per ellisr@ leave empty for now
  return "";
}

std::string osVersion() {
  struct utsname buf;
  if (uname(&buf) != 0) {
    LOG(ERROR) << "uname != 0";
  }
  std::string version = buf.release;
  return version;
}

std::string macAddress() {
  int sock = socket(AF_INET, SOCK_DGRAM, IPPROTO_IP);
  if (sock == -1) {
    LOG(ERROR) << "couldn't connect to socket";
    return "";
  }

  char buf2[1024];
  struct ifconf ifc;
  ifc.ifc_len = sizeof(buf2);
  ifc.ifc_buf = buf2;
  if (ioctl(sock, SIOCGIFCONF, &ifc) == -1) {
    LOG(ERROR) << "couldn't connect to socket";
    return "";
  }

  struct ifreq* it = ifc.ifc_req;
  const struct ifreq* const end = it + (ifc.ifc_len / sizeof(struct ifreq));

  unsigned char mac_address[6] = {0};
  struct ifreq ifr;
  for (; it != end; ++it) {
    strcpy(ifr.ifr_name, it->ifr_name);
    if (ioctl(sock, SIOCGIFFLAGS, &ifr) != 0) {
      LOG(ERROR) << "couldn't connect to socket";
      return "";
    }
    if (ifr.ifr_flags & IFF_LOOPBACK) {
      continue;
    }
    // TODO: will we want this?
    // if (ifr.ifr_flags & (IFF_UP|IFF_RUNNING) != (IFF_UP|IFF_RUNNING)) {
    //   continue;
    // }
    if (ioctl(sock, SIOCGIFHWADDR, &ifr) == 0) {
      memcpy(mac_address, ifr.ifr_hwaddr.sa_data, 6);
      break;
    }
  }

  char mac[100];
  sprintf(mac, "%02x:%02x:%02x:%02x:%02x:%02x", mac_address[0], mac_address[1],
          mac_address[2], mac_address[3], mac_address[4], mac_address[5]);
  return mac;
}

std::string hostId() {
  std::string mac = macAddress();
  return std::to_string(hashing(mac));
}

std::string company() {
  // TODO: hard-coded for now
  return "GOOGLE";
}

cuttlefish::MetricsEvent::VmmType vmmManager() {
  auto config = cuttlefish::CuttlefishConfig::Get();
  CHECK(config) << "Could not open cuttlefish config";
  auto vmm = config->vm_manager();
  if (vmm == cuttlefish::vm_manager::CrosvmManager::name()) {
    return cuttlefish::MetricsEvent::CUTTLEFISH_VMM_TYPE_CROSVM;
  }
  if (vmm == cuttlefish::vm_manager::QemuManager::name()) {
    return cuttlefish::MetricsEvent::CUTTLEFISH_VMM_TYPE_QEMU;
  }
  return cuttlefish::MetricsEvent::CUTTLEFISH_VMM_TYPE_UNSPECIFIED;
}

std::string vmmVersion() {
  // TODO: per ellisr@ leave empty for now
  return "";
}

uint64_t epochTime() {
  uint64_t microseconds_since_epoch =
      std::chrono::duration_cast<std::chrono::microseconds>(
          std::chrono::system_clock::now().time_since_epoch())
          .count();
  return microseconds_since_epoch;
}

cuttlefish::CuttlefishLogEvent* sampleEvent() {
  cuttlefish::CuttlefishLogEvent* event = new cuttlefish::CuttlefishLogEvent();
  event->set_device_type(
      cuttlefish::CuttlefishLogEvent::CUTTLEFISH_DEVICE_TYPE_HOST);
  return event;
}

std::string protoToStr(LogEvent* event) {
  std::string output;
  if (!event->SerializeToString(&output)) {
    LOG(ERROR) << "Could not save the proto file! Permission denied";
  }
  return output;
}

#if 0
/* For debugging with a local clearcut instance */
#define CLEARCUT_URL "http://<your hostname>/log"
#define CLEARCUT_PORT 27910L
#else
//#define CLEARCUT_URL "https://play.googleapis.com/log"
#define CLEARCUT_URL "https://play.google.com/log?format=json&hasfast=true"
#define CLEARCUT_PORT 80L
#endif

void postReq(const std::string& output, size_t size) {
  char errbuf[CURL_ERROR_SIZE];
  CURLcode res;
  CURL* curl;

  LOG(DEBUG) << "Metrics: Message being sent";

  curl = curl_easy_init();
  if (!curl) {
    LOG(ERROR) << "Metrics: Failed to initialize curl";
    return;
  }

  curl_easy_setopt(curl, CURLOPT_ERRORBUFFER, errbuf);
  errbuf[0] = 0;

  curl_easy_setopt(curl, CURLOPT_URL, CLEARCUT_URL);
  curl_easy_setopt(curl, CURLOPT_PORT, CLEARCUT_PORT);

  /* CURLOPT_POSTFIELDS interprets a null-terminated string, unless
   * CURLOPT_POSTFIELDSIZE is specified, which allows setting the total body
   * size.
   * This is required as the values that are being sent are binary, using
   * string only as a container. */
  curl_easy_setopt(curl, CURLOPT_POSTFIELDS, output.c_str());
  curl_easy_setopt(curl, CURLOPT_POSTFIELDSIZE, size);

  res = curl_easy_perform(curl);
  if (res != CURLE_OK) {
    size_t len = strlen(errbuf);
    LOG(ERROR) << "Metrics: curl failed with code: " << res;
    if (len) {
      LOG(ERROR) << "Metrics: curl error: " << errbuf;
    } else {
      LOG(ERROR) << "Metrics: curl error: " << curl_easy_strerror(res);
    }
  } else {
    LOG(DEBUG) << "Metrics: Upload successful";
  }
  curl_easy_cleanup(curl);
}
}  // namespace metrics
