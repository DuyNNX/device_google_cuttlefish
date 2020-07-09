/*
 * Copyright (C) 2018 The Android Open Source Project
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


#include <android-base/logging.h>
#include <gflags/gflags.h>
#include <unistd.h>

#include <iostream>

#include "Request.h"
#include "Response.h"
#include "utils.h"
#include "common/libs/fs/shared_fd.h"
#include "host/libs/config/logging.h"

using namespace cuttlefish;
static constexpr char defaultLocation[] = "/tmp/cttlfsh_allocd.sock";

DEFINE_string(socket_path, defaultLocation, "Socket path");
DEFINE_bool(id, false, "Request new UUID");
DEFINE_bool(ifcreate, false, "Request a new Interface");
DEFINE_string(ifdestroy, "", "Request an interface be destroied");
DEFINE_bool(shutdown, false, "Shutdown Resource Allocation Server");

int main(int argc, char* argv[]) {
  cuttlefish::DefaultSubprocessLogging(argv);
  google::ParseCommandLineFlags(&argc, &argv, true);

  SharedFD monitor_socket = cuttlefish::SharedFD::SocketLocalClient(
      FLAGS_socket_path, false, SOCK_STREAM);
  if (!monitor_socket->IsOpen()) {
    // LOG(ERROR) << "Unable to connect to launcher monitor at " << monitor_path
    LOG(ERROR) << "Unable to connect to launcher monitor on "
               << FLAGS_socket_path << ": " << monitor_socket->StrError();
    return 1;
  }

  int send_flags = 0;
  int recv_flags = 0;

  if (FLAGS_id) {
    IDReqest req;
    monitor_socket->Send(&req, sizeof(req), send_flags);
    IDResponse resp(RequestStatus::None, -1);
    monitor_socket->Recv(&resp, sizeof(resp), recv_flags);

    std::cout << "New ID operation: " << StatusToStr(resp.Status) << std::endl;
    std::cout << "New ID: " << resp.ID << std::endl;
  }

  if (FLAGS_ifcreate) {
    CreateInterfaceRequest req;
    req.uid = geteuid();
    req.iface = IfaceType::mtap;
    monitor_socket->Send(&req, sizeof(req), send_flags);

    CreateInterfaceResponse resp(RequestStatus::None, "");
    auto rptr = reinterpret_cast<Response*>(&resp);
    monitor_socket->Recv(rptr, sizeof(Response), recv_flags);

    monitor_socket->Recv(&resp.InterfaceName, resp.len, recv_flags);

    std::cout << "Create Interface operation: " << StatusToStr(resp.Status)
              << std::endl;
    std::cout << resp.InterfaceName << std::endl;
  }

  if (!FLAGS_ifdestroy.empty()) {
    DestroyInterfaceRequest req(FLAGS_ifdestroy);
    LOG(INFO) << "Request Interface : '" << FLAGS_ifdestroy << "' be removed";
    monitor_socket->Send(&req, sizeof(req), send_flags);

    DestroyInterfaceResponse resp(RequestStatus::None);
    monitor_socket->Recv(&resp, sizeof(resp), recv_flags);

    std::cout << "Destroy Interface operation: " << StatusToStr(resp.Status)
              << std::endl;
  }

  if (FLAGS_shutdown) {
    ShutdownReqest req;
    monitor_socket->Send(&req, sizeof(req), send_flags);
    ShutdownResponse resp(RequestStatus::None);
    monitor_socket->Recv(&resp, sizeof(resp), recv_flags);

    std::cout << "Shutdown operation: " << StatusToStr(resp.Status)
              << std::endl;
  }

  return 0;
}
