/*
 * Copyright (C) 2017 The Android Open Source Project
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

#include <string>
#include <thread>

#include <gflags/gflags.h>
#include <glog/logging.h>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/shared_select.h"
#include "host/commands/virtual_usb_manager/usbip/server.h"
#include "host/commands/virtual_usb_manager/vadb/virtual_adb_server.h"

DEFINE_int32(
    usb_v1_fd, -1,
    "A file descriptor pointing to the USB v1 open socket or -1 to create it");
DEFINE_string(usb_v1_socket, "",
             "A path to a unix socket to open for usb");
DEFINE_string(usb_ip_socket, "",
             "A path to a unix socket to open for usb-ip");
DEFINE_int32(vhci_port, -1,
             "USB Virtual Host Controller Interface port");

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  google::ParseCommandLineFlags(&argc, &argv, true);

  cvd::SharedFD usb_v1_server;

  if (FLAGS_usb_v1_fd > 0) {
    usb_v1_server = cvd::SharedFD::Dup(FLAGS_usb_v1_fd);
  } else if (FLAGS_usb_v1_socket.size()) {
    LOG(INFO) << "Starting server at " << FLAGS_usb_v1_socket;
    usb_v1_server = cvd::SharedFD::SocketLocalServer(FLAGS_usb_v1_socket.c_str(), false,
                                                     SOCK_STREAM, 0666);
  } else {
    LOG(FATAL) << "Neither -usb_v1_fd nor -usb_v1_socket was set";
    return 1;
  }

  if (!usb_v1_server->IsOpen()) {
    LOG(ERROR) << "Error openning USB v1 server: " << usb_v1_server->StrError();
    return 2;
  }

  vadb::VirtualADBServer adb_{usb_v1_server, FLAGS_vhci_port,
                              FLAGS_usb_ip_socket};
  vadb::usbip::Server usbip_{FLAGS_usb_ip_socket, adb_.Pool()};

  CHECK(usbip_.Init()) << "Could not start USB/IP server";

  for (;;) {
    cvd::SharedFDSet fd_read;
    fd_read.Zero();

    adb_.BeforeSelect(&fd_read);
    usbip_.BeforeSelect(&fd_read);

    int ret = cvd::Select(&fd_read, nullptr, nullptr, nullptr);
    if (ret <= 0) continue;

    adb_.AfterSelect(fd_read);
    usbip_.AfterSelect(fd_read);
  }

  return 0;
}
