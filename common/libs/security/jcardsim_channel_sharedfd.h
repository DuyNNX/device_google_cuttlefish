#pragma once

#include <keymaster/serializable.h>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/security/jcardsim_channel.h"
namespace cuttlefish {

/*
 * Interface for communication channels that synchronously communicate SE HAL
 * IPC/RPC calls. Sends messages over a file descriptor.
 */
class SharedFdJcardsimChannel : public JcardsimChannel {
 public:
  SharedFdJcardsimChannel(SharedFD input, SharedFD output);

  bool SendRequest(JcardsimCommand command,
                   const std::vector<uint8_t>& message) override;
  bool SendResponse(JcardsimCommand command,
                    const std::vector<uint8_t>& message) override;
  ManagedJcardsimMessage ReceiveMessage() override;

 private:
  SharedFD input_;
  SharedFD output_;
  bool SendMessage(JcardsimCommand command, bool response,
                   const std::vector<uint8_t>& message);
};

}  // namespace cuttlefish