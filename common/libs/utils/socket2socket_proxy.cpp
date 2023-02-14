/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include "common/libs/utils/socket2socket_proxy.h"

#include <poll.h>
#include <sys/socket.h>

#include <cstring>
#include <functional>
#include <memory>
#include <ostream>
#include <string>
#include <thread>

#include <android-base/logging.h>

namespace cuttlefish {
namespace {

void Forward(const std::string& label, SharedFD from, SharedFD to) {
  LOG(DEBUG) << "[" << label << "] Proxy thread started. Starting copying data";
  auto success = to->CopyAllFrom(*from);
  if (!success) {
    if (from->GetErrno()) {
      LOG(ERROR) << "[" << label << "] Error reading: " << from->StrError();
    }
    if (to->GetErrno()) {
      LOG(ERROR) << "[" << label << "] Error writing: " << to->StrError();
    }
  }
  to->Shutdown(SHUT_WR);
  LOG(DEBUG) << "[" << label << "] Proxy thread completed";
}

void SetupProxying(const std::string& label, SharedFD client, SharedFD target) {
  LOG(DEBUG) << "[" << label << "] Launching proxy threads";
  std::thread client2target(Forward, label + "_c2t", client, target);
  std::thread target2client(Forward, label + "_t2c", target, client);
  client2target.detach();
  target2client.detach();
}

}  // namespace

ProxyServer::ProxyServer(std::string label, SharedFD server,
                         std::function<SharedFD()> clients_factory)
      : label_(std::move(label)),
        server_fd_(std::move(server)),
        clients_factory_(std::move(clients_factory)),
        running_(true) {
  server_ = std::thread([&]() {
    std::vector<PollSharedFd> server_poll = {{.fd = server_fd_, .events = POLLIN}};

    while (server_fd_->IsOpen() && running_) {
      server_poll[0].revents = 0;

      // This thread maybe shutdown from outside, so wait only 2 seconds for
      // the socket to become available to check the running_ flag
      const int poll_result = SharedFD::Poll(server_poll, 2 * 1000);
      if (poll_result < 0) {
        LOG(ERROR) << "[" << label_ << "] Failed to poll to wait for incoming connection";
        continue;
      }
      if (!(server_poll[0].revents & POLLIN)) {
        // We didn't receive any incoming connections during waiting
        // for poll, so starting again.
        continue;
      }
      if (!running_) return;

      auto client = SharedFD::Accept(*server_fd_);
      if (!client->IsOpen()) {
        LOG(ERROR) << "[" << label_ << "] Failed to accept incoming connection: "
                   << client->StrError();
        continue;
      }
      auto target = clients_factory_();
      if (target->IsOpen()) {
        SetupProxying(label_, client, target);
      } else {
        LOG(ERROR) << "[" << label_ << "] Cannot connect to the target to setup proxying: "
                   << target->StrError();
      }
      // The client will close when it goes out of scope here if the target
      // didn't open.
    }

    running_ = false;
  });
}

void ProxyServer::Join() {
  if (server_.joinable()) {
    server_.join();
  }
}

void ProxyServer::Stop() {
  running_ = false;
  if (server_.joinable()) {
    server_.join();
  }
}

ProxyServer::~ProxyServer() {
  Stop();
}

void Proxy(const std::string& label, SharedFD server, std::function<SharedFD()> conn_factory) {
  ProxyServer proxy(label, std::move(server), std::move(conn_factory));
  proxy.Join();
}

std::unique_ptr<ProxyServer> ProxyAsync(const std::string& label, SharedFD server,
                                        std::function<SharedFD()> conn_factory) {
  return std::unique_ptr<ProxyServer>(
      new ProxyServer(label, std::move(server), std::move(conn_factory)));
}

}  // namespace cuttlefish
