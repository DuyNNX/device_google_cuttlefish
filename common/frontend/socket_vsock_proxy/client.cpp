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

#include "common/frontend/socket_vsock_proxy/client.h"

#include <string>

namespace {

bool IsIpv6(const std::string& address) {
  return address.find(':') != std::string::npos;
}

cuttlefish::SharedFD StartIpv4(const std::string& host, int port) {
  return cuttlefish::SharedFD::SocketClient(host, port, SOCK_STREAM);
}

cuttlefish::SharedFD StartIpv6(const std::string& host, int port) {
  const std::string interface_delimiter = "%";
  const size_t host_interface_position = host.find(interface_delimiter);

  std::string host_name;
  std::string interface_name;
  if (host_interface_position != std::string::npos) {
    host_name = host.substr(0, host_interface_position);
    interface_name = host.substr(host_interface_position + interface_delimiter.length(),
                                 host.length());
  } else {
    host_name = host;
  }

  return cuttlefish::SharedFD::Socket6Client(host_name, interface_name, port, SOCK_STREAM);
}

}

namespace cuttlefish {

TcpClient::TcpClient(const char* host, int port) : host_(host), port_(port) {}

cuttlefish::SharedFD TcpClient::Start(int& last_failure_reason) {
  cuttlefish::SharedFD client;

  if (IsIpv6(this->host_)) {
    client = StartIpv6(this->host_, this->port_);
  } else {
    client = StartIpv4(this->host_, this->port_);
  }

  if (client->IsOpen()) {
    last_failure_reason = 0;
    LOG(DEBUG) << "Connected to socket:" << this->host_ << ":" << this->port_;
    return client;
  } else {
    // Don't log if the previous connection failed with the same error
    if (last_failure_reason != client->GetErrno()) {
      last_failure_reason = client->GetErrno();
      LOG(ERROR) << "Unable to connect to tcp server: " << client->StrError();
    }
  }

  return client;
}

VsockClient::VsockClient(int id, int port) : id_(id), port_(port) {}

cuttlefish::SharedFD VsockClient::Start(int& last_failure_reason) {
  auto vsock_socket = cuttlefish::SharedFD::VsockClient(this->id_, this->port_, SOCK_STREAM);

  if (vsock_socket->IsOpen()) {
    last_failure_reason = 0;
    LOG(DEBUG) << "Connected to vsock:" << this->id_ << ":"
                << this->port_;
  } else {
    // Don't log if the previous connection failed with the same error
    if (last_failure_reason != vsock_socket->GetErrno()) {
      last_failure_reason = vsock_socket->GetErrno();
      LOG(ERROR) << "Unable to connect to vsock server: "
                 << vsock_socket->StrError();
    }
  }
  return vsock_socket;
}

}