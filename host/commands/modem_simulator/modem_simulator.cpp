

#include "modem_simulator.h"
#include "sim_service.h"
#include "network_service.h"

namespace cvd {


ModemSimulator::ModemSimulator() {
  LOG(INFO) << "ModemSimulator";
  thread_looper_ = std::make_shared<ThreadLooper>();
}

ModemSimulator::~ModemSimulator() {
  LOG(INFO) << "~ModemSimulator";
}

void ModemSimulator::Initialize(std::shared_ptr<ChannelMonitor> channel_monitor) {
  LOG(INFO) << "Initialize";

  channel_monitor_ = channel_monitor;
  RegisterModemService();
}

std::shared_ptr<ModemSimulator> ModemSimulator::GetSharedPtr() {
  LOG(INFO) << "GetModemSimulatorSharedPtr";
  return shared_from_this();
}

void ModemSimulator::RegisterModemService() {
  modem_services_.push_back(std::make_shared<SimService>(channel_monitor_, thread_looper_));
  modem_services_.push_back(std::make_shared<NetworkService>(channel_monitor_, thread_looper_));
}

void ModemSimulator::DispatchCommand(cvd::SharedFD& client, std::string command) {
  CommandHandler* handler = nullptr;

  for (auto service : modem_services_) {
    handler = service->GetCommandHandler(command);
    if (handler != nullptr) {
      LOG(INFO) << "Found " << command << "handler";
      handler->HandleCommand(client, command);
      break;
    }
  }

  if (handler == nullptr) {
    LOG(INFO) << "Not supported AT command: " << command;
    std::string response("+CME ERROR: 3\r");
    client->Write(response.data(), response.size());
  }
}

void ModemSimulator::OnFirstClientConnected(cvd::SharedFD& client) {
  auto c = client;
}

void ModemSimulator::SaveModemState() {

}

};
