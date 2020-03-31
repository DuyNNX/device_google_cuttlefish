
#pragma once

#include <map>
#include <functional>

#include <gflags/gflags.h>
#include <android-base/logging.h>

#include "channel_monitor.h"
#include "thread_looper.h"
#include "command_parser.h"

namespace cvd {


enum ModemServiceType : int {
  kSimService = 0,
  kNetworkService = 1,
  kDataService = 2,
  kCallService = 3,
  kSmsService = 4,
  kSsService = 5,
  kStkService = 6,
  kMiscService = 7,
};


struct CommandHandler {
  enum MatchMode {FULL_MATCH = 0, PARTIAL_MATCH = 1};

  std::string command_;
  MatchMode match_mode_;

  std::optional<std::function<void(cvd::SharedFD&, std::string)>>
      p_command_handler_;
  std::optional<std::function<void(cvd::SharedFD&)>>
      f_command_handler_;

  template <typename Object, typename Method>
  CommandHandler(std::string command, Object obj, Method func):
    command_(command), match_mode_(FULL_MATCH) {
    f_command_handler_ =
       std::bind(func, obj, std::placeholders::_1);
  }

  template <typename Object, typename Method>
  CommandHandler(std::string command, MatchMode mode, Object obj, Method func):
    command_(command), match_mode_(mode) {
      p_command_handler_ =
          std::bind(func, obj, std::placeholders::_1, std::placeholders::_2);
  }

  int Compare(std::string command) {
    int result = -1;
    if (match_mode_ == PARTIAL_MATCH) {
      result = command.compare(2, command_.size(), command_);  // skip "AT"
    } else {
      result = command.compare(2, command.size(), command_);
    }
    return result;
  }

  void HandleCommand(cvd::SharedFD& client, std::string command) {
    if (match_mode_ == PARTIAL_MATCH && p_command_handler_ != nullptr) {
      (*p_command_handler_)(client, command);
    } else if (match_mode_ == FULL_MATCH && f_command_handler_ != nullptr) {
      (*f_command_handler_)(client);
    } else {
      LOG(ERROR) << "Mismatched mode and handler, CHECK!";
    }
  }
};


class ModemService {
public:
  ModemService(
      std::shared_ptr<ChannelMonitor> channel_monitor,
      std::vector<CommandHandler>* command_mathcer);

  virtual ~ModemService();

  virtual void InitializeServiceState();
  virtual void ResetServiceState();

  CommandHandler* GetCommandHandler(std::string command);

  void HandleCommandDefaultSupported(cvd::SharedFD& client);
  void HandleCommandDefaultUnsupported(cvd::SharedFD& client);

  void onCommandComplete(cvd::SharedFD& client, std::string response);
  void onCommandComplete(cvd::SharedFD& client, std::vector<std::string> responses);
  void onUnsolicitedResponse(std::string unsol_response);

private:
  std::shared_ptr<ChannelMonitor> channel_monitor_;
  std::vector<CommandHandler>* command_handlers_;
};

};  // namespace cvd
