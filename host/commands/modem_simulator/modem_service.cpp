
#include "modem_service.h"

namespace cvd {

ModemService::ModemService(
    std::shared_ptr<ChannelMonitor> channel_monitor,
    std::vector<CommandHandler>* command_handlers):
  channel_monitor_(channel_monitor),
  command_handlers_(command_handlers) {

  LOG(INFO) << "ModemService this " << this;
  InitializeServiceState();
}

ModemService::~ModemService() {
  LOG(INFO) << "~ModemService";
}

CommandHandler* ModemService::GetCommandHandler(std::string command) {
  for (auto& handler : *command_handlers_) {
    if (handler.Compare(command) == 0) {
      LOG(INFO) << "Found";
      return &handler;
    }
  }

  return nullptr;
}

void ModemService::HandleCommandDefaultSupported(cvd::SharedFD& client) {
  std::string response{"OK\r"};
  client->Write(response.data(), response.size());
}

void ModemService::HandleCommandDefaultUnsupported(cvd::SharedFD& client) {
  std::string response{"+CME ERROR: 3\r"};
  client->Write(response.data(), response.size());
}

void ModemService::onCommandComplete(cvd::SharedFD& client, std::string response) {
  if (response.empty()) {
    LOG(INFO) << "Invalid response, ignore!";
    return;
  }

  if (response.back() != '\r') {
    response.append(sizeof('\r'), '\r');
  }
  client->Write(response.data(), response.size());
}

void ModemService::onCommandComplete(cvd::SharedFD& client,
                                     std::vector<std::string> responses) {
  for (auto& response : responses) {
    onCommandComplete(client, response);
  }
}

void ModemService::onUnsolicitedResponse(std::string unsol_response) {
  if (!unsol_response.empty()) {
    LOG(INFO) << "Invalid unsolicited response, ignore!";
    return;
  }

  auto clients = channel_monitor_->getClients();
  if (!clients.empty()) {
    if (unsol_response.back() != '\r') {
      unsol_response.append(sizeof('\r'), '\r');
    }
    // the first accepted client default to be unsolicited command channel?
    auto client = clients.front();
    client->Write(unsol_response.data(), unsol_response.size());
  }
}

void ModemService::InitializeServiceState() {

}

void ModemService::ResetServiceState() {

}

};
