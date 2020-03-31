
#pragma once

#include "modem_service.h"

namespace cvd {

enum SimStatus {
  SIM_STATUS_ABSENT = 0,
  SIM_STATUS_NOT_READY,
  SIM_STATUS_READY,
  SIM_STATUS_PIN,
  SIM_STATUS_PUK,
  SIM_STATUS_NETWORK_PERSONALIZATION
};


class SimService : public ModemService, public std::enable_shared_from_this<SimService>  {
public:
  SimService(std::shared_ptr<ChannelMonitor> channel_monitor,
      std::shared_ptr<ThreadLooper> thread_looper);
  ~SimService();

  void InitializeCommandMatcher();

  virtual void InitializeServiceState();
  virtual void ResetServiceState();

  void HandleSIMStatusReq(cvd::SharedFD& client);
  void HandleChangeOrEnterPIN(cvd::SharedFD& client, std::string command);
  void HandleSIM_IO(cvd::SharedFD& client, std::string command);
  void HandleGetIMSI(cvd::SharedFD& client);
  void HandleFacilityLock(cvd::SharedFD& client, std::string command);
//  void handleOpenLogicalChannel(cvd::SharedFD& client, std::string command);
//  void handleCloseLogicalChannel(cvd::SharedFD& client, std::string command);
//  void handleTransmitLogicalChannel(cvd::SharedFD& client, std::string command);

  void TestTimerCallback();

  void TestTimerCallback1(const SimStatus& sim_status);



private:
  struct PinStatus {
    std::string pin_;
    std::string puk_;
    int pin_remaining_times_;
    int puk_remaining_times_;

    bool VerifyPIN(const std::string& pin);
    bool VerifyPUK(const std::string& puk);
    bool ChangePIN(const std::string& pin_or_puk, const std::string& new_pin);
    bool ChangePUK(const std::string& puk, const std::string& new_puk);
  };

  struct FacilityLock {
    // password default to be pin except FD ?
    enum LockType {
      AO = 1,  // Barr all outgoing calls
      OI = 2,  // Barr all outgoing international calls
      OX = 3,  // Barr all outgoing international calls, except to Home Country
      AI = 4,  // Barr all incoming calls
      IR = 5,  // Barr all call, when roaming outside Home Country
      AB = 6,  // All barring services
      AG = 7,  // All outgoing barring services
      AC = 8,  // All incoming barring services
      SC = 9,  // PIN enable/disable
      FD = 10,  // SIM fixed FDN dialing lock, PIN2 is required as a password
    };

    enum Mode {
      UNLOCK = 0,
      LOCK = 1,
      QUERY = 2,
      UNKNOWN = 3,  // for default class specified
    };

    enum Class : int32_t {
      DEFAULT = 7,      // all classes
      VOICE = 1 << 0,   // telephony
      DATA = 1 << 1,    // to all bear service
      FAX = 1 << 2,     // facsimile services
      SMS = 1 << 3,     // short message services
    };

    std::map<Class, Mode> status_;

    FacilityLock() {
      status_ = {
          {DEFAULT, UNLOCK}, {VOICE, UNLOCK},
          {DATA, UNLOCK}, {FAX, UNLOCK}, {SMS, UNLOCK}};
    };
  };

  std::map<std::string, FacilityLock> facility_lock_;

  SimStatus sim_status_;
  PinStatus pin1_status_;
  PinStatus pin2_status_;
  std::string imsi_;

  void InitializeSimStatus();
  void InitializeSimFileSystem();
  void InitializeFacilityLock();

  std::vector<CommandHandler> command_handlers_;
  std::shared_ptr<ThreadLooper> thread_looper_;

  std::map<std::string, std::string> sim_file_system_;
};



};
