
#pragma once

#include <vector>
#include <memory>
#include <thread>

#include "common/libs/fs/shared_select.h"

namespace cvd {

class ModemSimulator;


enum ModemSimulatorExitCodes : int {
  kSuccess = 0,
  kSelectError = 1,
  kServerError = 2,
};

class ChannelMonitor {
public:
  ChannelMonitor(std::shared_ptr<ModemSimulator> modem, cvd::SharedFD server);

  ChannelMonitor(const ChannelMonitor&) = delete;
  ChannelMonitor& operator=(const ChannelMonitor&) = delete;

  void ReadCommand(cvd::SharedFD& client);

  // For modem services to send unsolicited commands
  std::vector<cvd::SharedFD>& getClients();

private:
  std::shared_ptr<ModemSimulator> modem_;
  cvd::SharedFD server_;
  std::thread monitor_thread_;

  // Support multiple client connections
  std::vector<cvd::SharedFD> clients_;
  std::mutex write_mutex_;

  std::string incomplete_command_;

  const int32_t MAX_AT_COMMAN_LENGTH = 4096;

  void AcceptIncomingConnections();
  void OnClientSocketClosed(int sock);

  [[noreturn]] void MonitorLoop();
};


};  // namespace cvd
