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

#include <set>

#include "common/frontend/socket_vsock_proxy/server.h"
#include "common/libs/utils/contains.h"

namespace {

bool socketErrorIsRecoverable(int error) {
  std::set<int> unrecoverable{EACCES, EAFNOSUPPORT, EINVAL, EPROTONOSUPPORT};
  return !cuttlefish::Contains(unrecoverable, error);
}

[[noreturn]] static void SleepForever() {
  while (true) {
    sleep(std::numeric_limits<unsigned int>::max());
  }
}

}

namespace cuttlefish {

TcpServer::TcpServer(int port) : port_(port) {}

cuttlefish::SharedFD TcpServer::Start() {
  cuttlefish::SharedFD server;

  server = cuttlefish::SharedFD::SocketLocalServer(this->port_, SOCK_STREAM);
  CHECK(server->IsOpen()) << "Could not start server on " << this->port_;

  return server;
}

VsockServer::VsockServer(int port) : port_(port) {}

// Intended to run in the guest
cuttlefish::SharedFD VsockServer::Start() {
  cuttlefish::SharedFD server;

  do {
    server = cuttlefish::SharedFD::VsockServer(this->port_, SOCK_STREAM);
    if (!server->IsOpen() && !socketErrorIsRecoverable(server->GetErrno())) {
      LOG(ERROR) << "Could not open vsock socket: " << server->StrError();
      // socket_vsock_proxy will now wait forever in the guest on encountering an
      // "unrecoverable" errno. This is to prevent churn from being restarted by
      // init.vsoc.rc.
      SleepForever();
    }
  } while (!server->IsOpen());

  return server;
}

DupServer::DupServer(int fd) : fd_(fd) {}

cuttlefish::SharedFD DupServer::Start() {
  cuttlefish::SharedFD server;

  server = cuttlefish::SharedFD::Dup(this->fd_);
  close(this->fd_);

  CHECK(server->IsOpen()) << "Could not start duplicate server of fd: " << this->fd_;

  return server;
}

}