#pragma once

#include "modem_service.h"

namespace cvd {

enum RadioState : int32_t {
  RADIO_STATE_OFF,
  RADIO_STATE_ON,
};


class NetworkService : public ModemService, public std::enable_shared_from_this<NetworkService> {
public:
  NetworkService(std::shared_ptr<ChannelMonitor> channel_monitor,
      std::shared_ptr<ThreadLooper> thread_looper);
  ~NetworkService();

  void InitializeCommandMatcher();

  virtual void InitializeServiceState();
  virtual void ResetServiceState();

  void handleRadioPowerReq(cvd::SharedFD& client);
  void handleRadioPower(cvd::SharedFD& client, std::string command);


private:
  std::vector<CommandHandler> command_handlers_;
  std::shared_ptr<ThreadLooper> thread_looper_;

  RadioState radio_state_;
};

}
