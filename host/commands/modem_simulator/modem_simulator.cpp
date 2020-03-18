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

#include <memory>

#include "modem_simulator.h"
#include "network_service.h"
#include "misc_service.h"
#include "call_service.h"
#include "sim_service.h"
#include "data_service.h"
#include "sms_service.h"
#include "sup_service.h"
#include "stk_service.h"

namespace cuttlefish {

ModemSimulator::ModemSimulator(int32_t modem_id) : modem_id_(modem_id) {
  thread_looper_ = std::make_shared<ThreadLooper>();
}

void ModemSimulator::LoadNvramConfig() {
  auto nvram_config = NvramConfig::Get();
  if (!nvram_config) {
    LOG(FATAL) << "Failed to obtain nvram config singleton";
    return;
  }
}

void ModemSimulator::Initialize(
    std::unique_ptr<ChannelMonitor>&& channel_monitor) {
  channel_monitor_ = std::move(channel_monitor);
  LoadNvramConfig();
  RegisterModemService();
}

void ModemSimulator::RegisterModemService() {
  modem_services_ = {
      {kSimService, std::make_shared<SimService>(
                        modem_id_, channel_monitor_.get(), thread_looper_)},
      {kNetworkService, std::make_shared<NetworkService>(
                            modem_id_, channel_monitor_.get(), thread_looper_)},
      {kCallService, std::make_shared<CallService>(
                         modem_id_, channel_monitor_.get(), thread_looper_)},
      {kDataService, std::make_shared<DataService>(
                         modem_id_, channel_monitor_.get(), thread_looper_)},
      {kSmsService, std::make_shared<SmsService>(
                        modem_id_, channel_monitor_.get(), thread_looper_)},
      {kSupService, std::make_shared<SupService>(
                        modem_id_, channel_monitor_.get(), thread_looper_)},
      {kStkService, std::make_shared<StkService>(
                        modem_id_, channel_monitor_.get(), thread_looper_)},
      {kMiscService, std::make_shared<MiscService>(
                         modem_id_, channel_monitor_.get(), thread_looper_)},
  };

  // For updating time
  modem_services_[kNetworkService]->DeliverModemServicePtr(
      kMiscService, modem_services_[kMiscService]);
  // For getting sim status and operator
  modem_services_[kNetworkService]->DeliverModemServicePtr(
      kSimService, modem_services_[kSimService]);

  // SimService hold weak_ptr of NetworkService
  modem_services_[kSimService]->DeliverModemServicePtr(
      kNetworkService, modem_services_[kNetworkService]);

  // For checking FDN or other facility lock
  modem_services_[kCallService]->DeliverModemServicePtr(
      kSimService, modem_services_[kSimService]);
  // For querying network registration state
  modem_services_[kCallService]->DeliverModemServicePtr(
      kNetworkService, modem_services_[kNetworkService]);

  // For stk service to access icc profile
  modem_services_[kStkService]->DeliverModemServicePtr(
      kSimService, modem_services_[kSimService]);

  // For sms service to query phone number
  modem_services_[kSmsService]->DeliverModemServicePtr(
      kSimService, modem_services_[kSimService]);
}

void ModemSimulator::DispatchCommand(const Client& client, std::string& command) {
  CommandHandler* handler = nullptr;

  auto iter = modem_services_.find(kSmsService);
  if (iter != modem_services_.end()) {
    auto sms_service =
        std::dynamic_pointer_cast<SmsService>(modem_services_[kSmsService]);
    if (sms_service->IsWaitingSmsPdu()) {
      sms_service->HandleSendSMSPDU(client, command);
      return;
    } else if (sms_service->IsWaitingSmsToSim()) {
      sms_service->HandleWriteSMSPduToSim(client, command);
      return;
    }
  }

  for (auto& service : modem_services_) {
    handler = service.second->GetCommandHandler(command);
    if (handler != nullptr) {
      handler->HandleCommand(client, command);
      break;
    }
  }

  if (handler == nullptr && client.type != Client::REMOTE) {
    LOG(DEBUG) << "Not supported AT command: " << command;
    client.SendCommandResponse(ModemService::kCmeErrorOperationNotSupported);
  }
}

void ModemSimulator::OnFirstClientConnected() {
  auto iter = modem_services_.find(kMiscService);
  if (iter != modem_services_.end()) {
    auto misc_service =
        std::dynamic_pointer_cast<MiscService>(modem_services_[kMiscService]);
    misc_service->TimeUpdate();
  }

  iter = modem_services_.find(kNetworkService);
  if (iter != modem_services_.end()) {
    auto network_service =
        std::dynamic_pointer_cast<NetworkService>(modem_services_[kNetworkService]);
    network_service->OnVoiceRegisterStateChanged();
    network_service->OnDataRegisterStateChanged();
  }
}

void ModemSimulator::SaveModemState() {
  auto iter = modem_services_.find(kSimService);
  if (iter != modem_services_.end()) {
    auto sim_service =
        std::dynamic_pointer_cast<SimService>(modem_services_[kSimService]);
    sim_service->SavePinStateToIccProfile();
    sim_service->SaveFacilityLockToIccProfile();
  }
}

bool ModemSimulator::IsWaitingSmsPdu() {
  auto iter = modem_services_.find(kSmsService);
  if (iter != modem_services_.end()) {
    auto sms_service =
        std::dynamic_pointer_cast<SmsService>(modem_services_[kSmsService]);
    return (sms_service->IsWaitingSmsPdu() | sms_service->IsWaitingSmsToSim());
  }
  return false;
}

}  // namespace cuttlefish
