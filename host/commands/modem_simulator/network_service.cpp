

#include "network_service.h"
#include <sstream>

namespace cvd {



NetworkService::NetworkService(std::shared_ptr<ChannelMonitor> channel_monitor,
    std::shared_ptr<ThreadLooper> thread_looper):
    ModemService(channel_monitor, &command_handlers_),
    thread_looper_(thread_looper) {
  LOG(INFO) << "NetworkService";

  InitializeCommandMatcher();

  InitializeServiceState();
}

NetworkService::~NetworkService() {
  LOG(INFO) << "~NetworkService";
}

void NetworkService::InitializeCommandMatcher() {
  command_handlers_ = {
      CommandHandler("+CFUN?", this, &NetworkService::handleRadioPowerReq),
      CommandHandler("+CFUN=", CommandHandler::PARTIAL_MATCH, this, &NetworkService::handleRadioPower),
  };
}

void NetworkService::InitializeServiceState() {
  radio_state_ = RADIO_STATE_OFF;
}

void NetworkService::ResetServiceState() {

}

void NetworkService::handleRadioPowerReq(cvd::SharedFD& client) {
  std::stringstream ss;
  ss << "+CFUN: " << radio_state_;

  std::vector<std::string> responses;
  responses.push_back(ss.str());
  responses.push_back("OK");

  onCommandComplete(client, responses);
}

void NetworkService::handleRadioPower(cvd::SharedFD& client, std::string command) {
  if (command == "AT+CFUN=0") {
    radio_state_ = RADIO_STATE_OFF;
  } else if (command == "AT+CFUN=1") {
    radio_state_ = RADIO_STATE_ON;
  }

  onCommandComplete(client, "OK");
}


};  // namespace cvd
