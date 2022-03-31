#include "host/commands/cvd_update_location/location_sender.h"

#include <algorithm>
#include <codecvt>
#include <cstddef>
#include <iomanip>
#include <iostream>
#include <map>
#include <vector>

#include "android-base/logging.h"
#include "common/libs/fs/shared_buf.h"

namespace cuttlefish {

LocationSender::LocationSender(SharedFD modem_simulator_client_fd)
    : modem_simulator_client_fd_(modem_simulator_client_fd) {}

bool LocationSender::Send(const std::string& content, uint32_t modem_id) {
  if (!modem_simulator_client_fd_->IsOpen()) {
    LOG(ERROR) << "Failed to connect to remote modem simulator, error: "
               << modem_simulator_client_fd_->StrError();
    return false;
  }
  return true;
}
}  // namespace cuttlefish
