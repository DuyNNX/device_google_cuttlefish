

#include "sim_service.h"

namespace cvd {

const int kSimPinSize = 4;
const int kSimPukSize = 8;
const int kSimPinMaxRetryTimes = 3;
const int kSimPukMaxRetryTimes = 10;

std::map<SimStatus, std::string> gSimStatusResponse = {
    {SIM_STATUS_ABSENT,     "+CME ERROR: 10"},
    {SIM_STATUS_NOT_READY,  "+CME ERROR: 14"},
    {SIM_STATUS_READY,      "+CPIN: READY"},
    {SIM_STATUS_PIN,        "+CPIN: SIM PIN"},
    {SIM_STATUS_PUK,        "+CPIN: SIM PUK"},
    {SIM_STATUS_NETWORK_PERSONALIZATION,  "+CPIN: PH-NET PIN"},
};

bool SimService::PinStatus::VerifyPIN(const std::string& pin) {
  if (pin_remaining_times_ <= 0) {
    return false;
  }

  if (pin != pin_) {
    pin_remaining_times_ -= 1;
    return false;
  }

  pin_remaining_times_ = kSimPinMaxRetryTimes;
  return true;
}

bool SimService::PinStatus::VerifyPUK(const std::string& puk) {
  if (pin_remaining_times_ <= 0) {
    return false;
  }

  if (puk != puk_) {
    puk_remaining_times_ -= 1;
    return false;
  }

  pin_remaining_times_ = kSimPinMaxRetryTimes;
  puk_remaining_times_ = kSimPukMaxRetryTimes;
  return true;
}

bool SimService::PinStatus::ChangePIN(const std::string& pin_or_puk,
                                      const std::string& new_pin) {
  bool result = false;
  auto len = pin_or_puk.length();
  if (len == kSimPinSize) {  // using old pin to change pin
    result = VerifyPIN(pin_or_puk);
  } else if (len == kSimPukSize) {  // using puk to change pin
    result = VerifyPUK(pin_or_puk);
  }

  if (!result) {
    LOG(INFO) << "Incorrect PIN no retry times";
    return false;
  }

  if (new_pin.length() != kSimPinSize) {
    LOG(ERROR) << "Invalid digit number for PIN";
    return false;
  }

  pin_ = new_pin;
  return true;
}

bool SimService::PinStatus::ChangePUK(const std::string& puk,
                                      const std::string& new_puk) {
  bool result = VerifyPUK(puk);
  if (!result) {
    LOG(INFO) << "Incorrect PUK or no retry times";
    return false;
  }

  if (new_puk.length() != kSimPukSize) {
    LOG(ERROR) << "Invalid digit number for PUK";
    return false;
  }

  puk_ = new_puk;
  return true;
};


SimService::SimService(std::shared_ptr<ChannelMonitor> channel_monitor,
    std::shared_ptr<ThreadLooper> thread_looper):
  ModemService(channel_monitor, &command_handlers_),
  thread_looper_(thread_looper) {
  LOG(INFO) << "SimService this: " << this;
  InitializeCommandMatcher();
  InitializeServiceState();
}

SimService::~SimService() {
  LOG(INFO) << "~SimService";
}

void SimService::InitializeCommandMatcher() {
  command_handlers_ = {
      CommandHandler("+CPIN?", this, &SimService::HandleSIMStatusReq),
      CommandHandler("+CPIN=", CommandHandler::PARTIAL_MATCH, this, &SimService::HandleChangeOrEnterPIN),
      CommandHandler("+CRSM=", CommandHandler::PARTIAL_MATCH, this, &SimService::HandleSIM_IO),
      CommandHandler("+CIMI", this, &SimService::HandleGetIMSI),
      CommandHandler("+CLCK=", CommandHandler::PARTIAL_MATCH, this, &SimService::HandleFacilityLock),
  };
}

void SimService::InitializeServiceState() {
  InitializeSimStatus();
  InitializeSimFileSystem();
  InitializeFacilityLock();
  imsi_ = "460000000000000"; // TODO
}

void SimService::ResetServiceState() {

}

void SimService::InitializeSimStatus() {
  sim_status_ = SIM_STATUS_READY;
}


void SimService::TestTimerCallback() {
  LOG(INFO) << "TestTimerCallback without delay";
}

void SimService::TestTimerCallback1(const SimStatus& sim_status) {
  LOG(INFO) << "TestTimerCallback with delay";
  LOG(INFO) << "SimStatus: " << sim_status;
}

void SimService::InitializeSimFileSystem() {
  sim_file_system_ = {  // TODO
      {"192,28436,0,0,15",  "+CRSM: 144,0,000000146f1404001aa0aa01020000"},
      {"176,28436,0,0,20",  "+CRSM: 144,0,416e64726f6964ffffffffffffffffffffffffff"},
      {"192,28433,0,0,15",  "+CRSM: 144,0,000000016f11040011a0aa01020000"},
      {"176,28433,0,0,1",   "+CRSM: 144,0,55"},
      {"192,12258,0,0,15",  "+CRSM: 144,0,0000000a2fe204000fa0aa01020000"},
      {"176,12258,0,0,10",  "+CRSM: 144,0,98101430121181157002"},
      {"192,28435,0,0,15",  "+CRSM: 144,0,000000016f13040011a0aa01020000"},
      {"176,28435,0,0,1",   "+CRSM: 144,0,55"},
      {"192,28472,0,0,15",  "+CRSM: 144,0,0000000f6f3804001aa0aa01020000"},
      {"176,28472,0,0,15",  "+CRSM: 144,0,ff30ffff3c003c03000c0000f03f00"},
      {"192,28617,0,0,15",  "+CRSM: 144,0,000000086fc9040011a0aa01020104"},
      {"178,28617,1,4,4",   "+CRSM: 144,0,01000000"},
      {"192,28618,0,0,15",  "+CRSM: 144,0,0000000a6fca040011a0aa01020105"},
      {"178,28618,1,4,5",   "+CRSM: 144,0,0000000000"},
      {"192,28589,0,0,15",  "+CRSM: 144,0,000000046fad04000aa0aa01020000"},
      {"176,28589,0,0,4",   "+CRSM: 144,0,00000003"},
      {"192,28438,0,0,15",  "+CRSM: 144,0,000000026f1604001aa0aa01020000"},
      {"176,28438,0,0,2",   "+CRSM: 144,0,0233"},
      {"192,28486,0,0,15",  "+CRSM: 148,4"},
      {"192,28621,0,0,15",  "+CRSM: 148,4"},
      {"192,28613,0,0,15",  "+CRSM: 144,0,000000f06fc504000aa0aa01020118"},
      {"178,28613,1,4,24",  "+CRSM: 144,0,43058441aa890affffffffffffffffffffffffffffffffff"},
      {"192,28480,0,0,15",  "+CRSM: 144,0,000000806f40040011a0aa01020120"},
      {"178,28480,1,4,32",  "+CRSM: 144,0,ffffffffffffffffffffffffffffffffffff07915155214365f7ffffffffffff"},
      {"192,28615,0,0,15",  "+CRSM: 144,0,000000406fc7040011a0aa01020120"},
      {"178,28615,1,4,32",  "+CRSM: 144,0,566f6963656d61696cffffffffffffffffff07915155674523f1ffffffffffff"},
      {"192,12037,0,0,15",  "+CRSM: 148,4"},
      {"192,28437,0,0,15",  "+CRSM: 148,4"},
      {"192,28478,0,0,15",  "+CRSM: 148,4" },
      {"192,28450,0,0,15",  "+CRSM: 148,4"},
      {"192,28456,0,0,15",  "+CRSM: 148,4"},
      {"192,28474,0,0,15",  "+CRSM: 148,4"},
      {"192,28481,0,0,15",  "+CRSM: 148,4" },
      {"192,28484,0,0,15",  "+CRSM: 148,4"},
      {"192,28493,0,0,15",  "+CRSM: 148,4"},
      {"192,28619,0,0,15",  "+CRSM: 148,4"},
      {"176,28506,0,0,4",   "144,0,00000013"}
  };
}

void SimService::InitializeFacilityLock() {
  // TODO
  facility_lock_ = {
      {"AO", FacilityLock()},
      {"OI", FacilityLock()},
      {"OX", FacilityLock()},
      {"AI", FacilityLock()},
      {"IR", FacilityLock()},
      {"AB", FacilityLock()},
      {"AG", FacilityLock()},
      {"AC", FacilityLock()},
      {"SC", FacilityLock()},
      {"FD", FacilityLock()},
  };
}

void SimService::HandleSIMStatusReq(cvd::SharedFD& client) {
  std::vector<std::string> responses;
  responses.push_back(gSimStatusResponse[sim_status_]);
  responses.push_back("OK");
  onCommandComplete(client, responses);

  thread_looper_->Post(makeSafeCallback(this, &SimService::TestTimerCallback)) ;
  std::chrono::seconds tt(1);
  thread_looper_->PostWithDelay(tt,
      makeSafeCallback(this, &SimService::TestTimerCallback1, sim_status_));
}

void SimService::HandleSIM_IO(cvd::SharedFD& client, std::string command) {
  std::vector<std::string> responses;

  CommandParser cmd(command);
  cmd.SkipPrefix();  // skip "AT+CRSM="
  auto iter = sim_file_system_.find(*cmd);
  if (iter != sim_file_system_.end()) {
    responses.push_back(iter->second);
    responses.push_back("OK");
  } else {
    responses.push_back("+CME ERROR: 3");
  }

  onCommandComplete(client, responses);
}

void SimService::HandleChangeOrEnterPIN(cvd::SharedFD& client, std::string command) {
  std::vector<std::string> responses;

  CommandParser cmd(command);
  cmd.SkipPrefix();  // skip "AT+CPIN="
  switch (sim_status_) {
    case SIM_STATUS_ABSENT:
      responses.push_back("+CME ERROR: 10");
      break;
    case SIM_STATUS_NOT_READY:
      responses.push_back("+CME ERROR: 14");
      break;
    case SIM_STATUS_READY: {
      /*
       * this may be a request to change the PIN with pin and new pin:
       *    AT+CPIN=pin,newpin
       */
      if (cmd->length() == 9 && cmd[4] == ',') {
        auto pin = cmd.GetNextStrWithCommaSepr();
        auto new_pin = cmd.GetNextStrWithCommaSepr();

        if (pin1_status_.ChangePIN(pin, new_pin) == true) {
          responses.push_back("OK");
        } else {
          responses.push_back("+CME ERROR: 16");  /* incorrect PIN */
        }
      } else {
        responses.push_back("+CME ERROR: 3");
      }
      break;
    }
    case SIM_STATUS_PIN: {  /* waiting for PIN */
      if (pin1_status_.VerifyPIN(*cmd) == true) {
        responses.push_back("OK");
        sim_status_ = SIM_STATUS_READY;
      } else {
        if (pin1_status_.pin_remaining_times_ <= 0) {
          sim_status_ = SIM_STATUS_PUK;
        }
        responses.push_back("+CME ERROR: 16");
      }
      break;
    }
    case SIM_STATUS_PUK: {
      /*
       * this may be a request to unlock the puk with new pin:
       *    AT+CPIN=puk,newpin
       */
      if (cmd->length() == 13 && cmd[8] == ',') {
        auto puk = cmd.GetNextStrWithCommaSepr();
        auto new_pin = cmd.GetNextStrWithCommaSepr();

        if (pin1_status_.ChangePIN(puk, new_pin) == true) {
          responses.push_back("OK");
          sim_status_ = SIM_STATUS_READY;
        } else {
          responses.push_back("+CME ERROR: 16");
          if (pin1_status_.puk_remaining_times_ <= 0) {
            sim_status_ = SIM_STATUS_ABSENT;
          }
        }
      }
      break;
    }
    default:
      responses.push_back("+CME ERROR: 3");
      break;
  }

  onCommandComplete(client, responses);
}

void SimService::HandleGetIMSI(cvd::SharedFD& client) {
  std::vector<std::string> responses;
  responses.push_back(imsi_);
  responses.push_back("OK");
  onCommandComplete(client, responses);
}

void SimService::HandleFacilityLock(cvd::SharedFD &client, std::string command) {
  CommandParser cmd(command);
  std::string lock = cmd.GetNextStr();
  int mode = cmd.GetNextInt();
  auto password = cmd.GetNextStr();
  FacilityLock::Class classx = FacilityLock::Class::DEFAULT;
  int c = cmd.GetNextInt();
  if (c != -1) {
    classx = static_cast<FacilityLock::Class>(c);
  }

  auto iter_lock = facility_lock_.find(lock);
  if (iter_lock == facility_lock_.end()) {
    onCommandComplete(client, "+CME ERROR: 3");
    return;
  }

  std::stringstream ss;
  std::vector<std::string> responses;
  auto& facility_lock = facility_lock_[lock];
  std::map<FacilityLock::Class, FacilityLock::Mode>::iterator iter_class =
      facility_lock.status_.begin();
  switch (mode) {
    case FacilityLock::Mode::QUERY: {
      // query specified class
      if (classx != FacilityLock::Class::DEFAULT) {
        iter_class = facility_lock.status_.find(classx);
        ss << "+CLCK: " << iter_class->second;
        responses.push_back(ss.str());
        responses.push_back("OK");
        break;
      }
      // default class
      iter_class = facility_lock.status_.begin();
      if (iter_class != facility_lock.status_.end() &&
          iter_class->second != FacilityLock::Mode::UNKNOWN) {
        ss << "+CLCK: " << iter_class->second;
        responses.push_back(ss.str());
        responses.push_back("OK");
        break;
      }

      // status different from classes
      iter_class++;  // skip default
      for (;iter_class != facility_lock.status_.end(); iter_class++) {
        ss.clear();
        ss << "+CLCK: " << iter_class->second << "," << iter_class->first;
        responses.push_back(ss.str());
        ss.str("");
      }
      responses.push_back("OK");
      break;
    }
    case FacilityLock::Mode::LOCK: {  //TODO
      break;
    }
    case FacilityLock::Mode::UNLOCK:
      break;
    default:
      responses.push_back("+CME ERROR: 3");
      break;
  }

  onCommandComplete(client, responses);
}

}
