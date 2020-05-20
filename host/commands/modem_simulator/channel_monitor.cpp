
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

#include <algorithm>

#include <android-base/strings.h>

#include "channel_monitor.h"
#include "modem_simulator.h"

namespace cvd {

constexpr int32_t kMaxCommandLength = 4096;

Client::Client() {
  write_mutex = new std::mutex();
}

Client::~Client() {
  delete write_mutex;
}

Client::Client(cvd::SharedFD fd) {
  type = RIL;
  client_fd = fd;
  incomplete_command = "";
  write_mutex = new std::mutex();
}

Client::Client(cvd::SharedFD fd, ClientType client_type) {
  type = client_type;
  client_fd = fd;
  incomplete_command = "";
  write_mutex = new std::mutex();
}

Client::Client(const Client& client) {
  type = client.type;
  client_fd = client.client_fd;
  incomplete_command = client.incomplete_command;
  write_mutex = new std::mutex();
}

bool Client::operator==(const Client& other) const {
  return client_fd == other.client_fd;
}

void Client::SendCommandResponse(std::string response) const {
  if (response.empty()) {
    LOG(DEBUG) << "Invalid response, ignore!";
    return;
  }

  if (response.back() != '\r') {
    response += '\r';
  }
  LOG(DEBUG) << " AT< " << response;

  std::lock_guard<std::mutex> autolock(*write_mutex);
  client_fd->Write(response.data(), response.size());
}

void Client::SendCommandResponse(std::vector<std::string>& responses) const {
  for (auto& response : responses) {
    SendCommandResponse(response);
  }
}

ChannelMonitor::ChannelMonitor(std::shared_ptr<ModemSimulator> modem,
    cvd::SharedFD server): modem_(modem), server_(server) {
  if (!cvd::SharedFD::Pipe(&read_pipe_, &write_pipe_)) {
    LOG(ERROR) << "Unable to create pipe, ignore";
  }

  monitor_thread_ = std::thread([this]() { MonitorLoop(); });
}

ChannelMonitor::~ChannelMonitor() {
    write_pipe_->Write("KO", sizeof("KO"));
    LOG(ERROR) << "waiting for monitor thread to join";
    monitor_thread_.join();
}

void ChannelMonitor::SetRemoteClient(cvd::SharedFD client, bool is_accepted) {
  Client remote_client(client, Client::REMOTE);

  if (is_accepted) {
    // There may be new data from remote client before select.
    remote_client.first_read_command_ = true;
    ReadCommand(remote_client);
  }
  remote_client.first_read_command_ = false;
  LOG(INFO) << "added one remote client";
  remote_clients_.push_back(remote_client);

  // Trigger monitor loop
  if (write_pipe_->IsOpen()) {
    write_pipe_->Write(" ", sizeof(""));
  } else {
    LOG(ERROR) << "Pipe created fail, can't trigger monitor loop";
  }
}

void ChannelMonitor::AcceptIncomingConnection() {
  auto client_fd  = cvd::SharedFD::Accept(*server_);
  if (!client_fd->IsOpen()) {
    LOG(ERROR) << "Error accepting connection on socket: " << client_fd->StrError();
  } else {
    Client client(client_fd);
  LOG(INFO) << "added one RIL client";
    clients_.push_back(client);
    if (clients_.size() == 1) {
      // The first connected client default to be the unsolicited commands channel
      modem_->OnFirstClientConnected();
    }
  }
}

void ChannelMonitor::ReadCommand(Client& client) {
  std::vector<char> buffer(kMaxCommandLength);
  auto bytes_read = client.client_fd->Read(buffer.data(), buffer.size());
  if (bytes_read <= 0) {
    if (errno == EAGAIN && client.type == Client::REMOTE &&
        client.first_read_command_) {
      LOG(ERROR) << "After read 'REM' from remote client, and before select "
          "no new data come.";
      return;
    }
    LOG(ERROR) << "Error reading from client fd: " << client.client_fd->StrError();
    client.client_fd->Close();  // Ignore errors here
    // Erase client from the vector clients
    auto& clients = client.type == Client::REMOTE ? remote_clients_ : clients_;
    auto iter = std::find(clients.begin(), clients.end(), client);
    if (iter != clients.end()) {
      clients.erase(iter);
    }
    return;
  }

  std::string& incomplete_command = client.incomplete_command;

  // Add the incomplete command from the last read
  auto commands = std::string{incomplete_command.data()};
  commands.append(buffer.data());

  incomplete_command.clear();
  incomplete_command.resize(0);

  // Replacing '\n' with '\r'
  commands = android::base::StringReplace(commands, "\n", "\r", true);

  // Split into commands and dispatch
  size_t pos = 0, r_pos = 0;  // '\r' or '\n'
  while (r_pos != std::string::npos) {
    if (modem_->IsWaitingSmsPdu()) {
      r_pos = commands.find('\032', pos);  // In sms, find ctrl-z
    } else {
      r_pos = commands.find('\r', pos);
    }
    if (r_pos != std::string::npos) {
      auto command = commands.substr(pos, r_pos - pos);
      if (command.size() > 0) {  // "\r\r" ?
        LOG(DEBUG) << "AT> " << command;
        modem_->DispatchCommand(client, command);
      }
      pos = r_pos + 1;  // Skip '\r'
    } else if (pos < commands.length()) {  // Incomplete command
      incomplete_command = commands.substr(pos);
      LOG(DEBUG) << "incomplete command: " << incomplete_command;
    }
  }
}

void ChannelMonitor::SendUnsolicitedCommand(std::string& response) {
  // The first accepted client default to be unsolicited command channel?
  auto iter = clients_.begin();
  if (iter != clients_.end()) {
    iter->SendCommandResponse(response);
  } else {
    LOG(DEBUG) << "No client connected yet.";
  }
}

void ChannelMonitor::SendRemoteCommand(cvd::SharedFD client, std::string& response) {
  auto iter = remote_clients_.begin();
  for (; iter != remote_clients_.end(); ++iter) {
    if (iter->client_fd == client) {
      iter->SendCommandResponse(response);
      return;
    }
  }
  LOG(DEBUG) << "Remote client has closed.";
}

void ChannelMonitor::CloseRemoteConnection(cvd::SharedFD client) {
  auto iter = remote_clients_.begin();
  for (; iter != remote_clients_.end(); ++iter) {
    if (iter->client_fd == client) {
      iter->client_fd->Close();
      iter->is_valid = false;
      //remote_clients_.erase(iter);

      // Trigger monitor loop
      if (write_pipe_->IsOpen()) {
        write_pipe_->Write("  ", 2);
        LOG(INFO) << "asking to remove clients";
      } else {
        LOG(ERROR) << "Pipe created fail, can't trigger monitor loop";
      }
      return;
    }
  }
  LOG(DEBUG) << "Remote client has been erased.";
}

static void removeInvalidClients(std::vector<Client> &clients) {
  auto iter = clients.begin();
  for (; iter != clients.end(); ) {
      if (iter->is_valid) {
          ++iter;
      } else {
          LOG(INFO) << "removed 1 client";
          iter = clients.erase(iter);
      }
  }
}

void ChannelMonitor::MonitorLoop() {
  do {
    cvd::SharedFDSet read_set;
    read_set.Set(server_);
    read_set.Set(read_pipe_);
    for (auto& client: clients_) {
        if (client.is_valid)
      read_set.Set(client.client_fd);
    }
    for (auto& client: remote_clients_) {
        if (client.is_valid)
      read_set.Set(client.client_fd);
    }
    int num_fds = cvd::Select(&read_set, nullptr, nullptr, nullptr);
    if (num_fds < 0) {
      LOG(ERROR) << "Select call returned error : " << strerror(errno);
      std::exit(kSelectError);
    } else if (num_fds > 0) {
      if (read_set.IsSet(server_)) {
        AcceptIncomingConnection();
      }
      if (read_set.IsSet(read_pipe_)) {
        std::string buf(2, ' ');
        read_pipe_->Read(buf.data(), buf.size());  // Empty pipe
        if (buf == std::string("KO")) {
            LOG(ERROR) << "got KO, return now";
            break;
        }
        // clean the lists
        removeInvalidClients(clients_);
        removeInvalidClients(remote_clients_);
      }
      for (auto& client : clients_) {
        if (read_set.IsSet(client.client_fd)) {
          ReadCommand(client);
        }
      }
      for (auto& client : remote_clients_) {
        if (read_set.IsSet(client.client_fd)) {
          ReadCommand(client);
        }
      }
    } else {
      // Ignore errors here
      LOG(ERROR) << "Select call returned error : " << strerror(errno);
    }
  } while (true);
}

};  // namespace cvd
