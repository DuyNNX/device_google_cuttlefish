#include <algorithm>
#include "channel_monitor.h"
#include "modem_simulator.h"

namespace cvd {

ChannelMonitor::ChannelMonitor(std::shared_ptr<ModemSimulator> modem,
    cvd::SharedFD server)
    : modem_(modem),
      server_(server) {
  monitor_thread_ = std::thread([this]() { MonitorLoop(); });
}

void ChannelMonitor::AcceptIncomingConnections() {
  auto client  = cvd::SharedFD::Accept(*server_);
  if (!client->IsOpen()) {
    LOG(ERROR) << "Error accepting connection on socket: " << client->StrError();
  } else {
    clients_.push_back(client);
    if (clients_.size() == 1) {
      // The first connected client default to be the unsolicited commands channel
      modem_->OnFirstClientConnected(client);
    }
  }
}

void ChannelMonitor::ReadCommand(cvd::SharedFD& client) {
  std::vector<char> buffer(MAX_AT_COMMAN_LENGTH);
  auto bytes_read = client->Read(buffer.data(), buffer.size());
  if (bytes_read <= 0) {
    LOG(ERROR) << "Error reading from client fd: " << client->StrError();
    client->Close();  // Ignore errors here
    auto iter = std::find(clients_.begin(), clients_.end(), client);
    clients_.erase(iter);
    return;
  }

  LOG(INFO) << "before commands: " << buffer.data();
  // Add the incomplete command from the last read
  auto commands = std::string{incomplete_command_.data()};
  commands.append(buffer.data());
  LOG(INFO) << "after commands: " << commands;

  incomplete_command_.clear();
  incomplete_command_.resize(0);

  size_t pos = 0, r_pos = 0, n_pos = 0;  // '\r' or '\n'

  // replacing '\n' with '\r'
  while (n_pos != std::string::npos) {
    n_pos = commands.find('\n', pos);
    if (n_pos != std::string::npos) {
      commands.replace(n_pos, 1, 1, '\r');
    }
    pos = n_pos + 1;
  }
  LOG(INFO) << "npos " << std::string::npos;
  pos = 0;
  // split into one command and dispatch
  while (r_pos != std::string::npos) {
    LOG(INFO) << "after command1: " << r_pos;
    r_pos = commands.find('\r', pos);
    LOG(INFO) << "after command1: " << r_pos;
    if (r_pos != std::string::npos) {
      auto command = commands.substr(pos, r_pos - pos);
      LOG(INFO) << "after command: " << command;
      if (command.size() > 0) {  // "\r\r" ?
        modem_->DispatchCommand(client, command);
      }
      pos = r_pos + 1;  // skip '\r'
    } else if (pos - (size_t)commands.data() < commands.length()) {  // end ?
      // incomplete command
      incomplete_command_ =
          commands.substr(pos, pos + commands.length() - (size_t)commands.data());
      LOG(INFO) << "incomplete command: " << incomplete_command_;
    }
  }
}

std::vector<cvd::SharedFD>& ChannelMonitor::getClients() {
  return clients_;  // For unsolicited commands
}

void ChannelMonitor::MonitorLoop() {
  LOG(INFO) << "Started monitoring sockets";
  do {
    cvd::SharedFDSet read_set;
    read_set.Set(server_);
    for (auto& client : clients_) {
      read_set.Set(client);
    }

    int num_fds = cvd::Select(&read_set, nullptr, nullptr, nullptr);
    if (num_fds < 0) {
      LOG(ERROR) << "Select call returned error : " << strerror(errno);
      std::exit(kSelectError);
    } else if (num_fds > 0) {
      if (read_set.IsSet(server_)) {
        AcceptIncomingConnections();
      }
      for (auto& client : clients_) {
        if (read_set.IsSet(client)) {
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
