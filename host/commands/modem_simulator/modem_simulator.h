
#include "channel_monitor.h"
#include "thread_looper.h"
#include "modem_service.h"


namespace cvd {


class ModemSimulator : public std::enable_shared_from_this<ModemSimulator> {
public:
  ModemSimulator();
  ~ModemSimulator();

  ModemSimulator(const ModemSimulator&) = delete;
  ModemSimulator& operator=(const ModemSimulator&) = delete;

  void Initialize(std::shared_ptr<ChannelMonitor> channel_monitor);

  std::shared_ptr<ModemSimulator> GetSharedPtr();

  void DispatchCommand(cvd::SharedFD& client, std::string command);
  void OnFirstClientConnected(cvd::SharedFD& client);
  void SaveModemState();

private:
  std::shared_ptr<ChannelMonitor> channel_monitor_;
  std::shared_ptr<ThreadLooper> thread_looper_;

  std::vector<std::shared_ptr<ModemService>> modem_services_;

  void RegisterModemService();
};


};
