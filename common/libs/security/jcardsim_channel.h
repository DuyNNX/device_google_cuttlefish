#pragma once

#include <keymaster/serializable.h>
#include "common/libs/transport/channel.h"

namespace cuttlefish {

enum JcardsimCommand : uint32_t {
  KM_APDU = 0,
};

struct JcardsimMessage {
  JcardsimCommand cmd;
  bool is_response;
  std::uint32_t payload_size;
  std::uint8_t payload[0];
};

/**
 * A destroyer for keymaster_message instances created with
 * CreateKeymasterMessage. Wipes memory from the keymaster_message instances.
 */
class JcardsimCommandDestroyer {
 public:
  void operator()(JcardsimMessage* ptr);
};

/** An owning pointer for a Jcardsim instance. */
using ManagedJcardsimMessage =
    std::unique_ptr<JcardsimMessage, JcardsimCommandDestroyer>;

/**
 * Allocates memory for a JcardsimMessage carrying a message of size
 * `payload_size`.
 */
ManagedJcardsimMessage CreateJcardsimMessage(JcardsimCommand command,
                                             bool is_response,
                                             std::size_t payload_size);

/*
 * Interface for communication channels that synchronously communicate
 * SE HAL IPC/RPC calls.
 *
 */
class JcardsimChannel {
 public:
  virtual bool SendRequest(JcardsimCommand command,
                           const std::vector<uint8_t>& message) = 0;
  virtual bool SendResponse(JcardsimCommand command,
                            const std::vector<uint8_t>& message) = 0;
  virtual ManagedJcardsimMessage ReceiveMessage() = 0;
  virtual ~JcardsimChannel() {}
};

}  // namespace cuttlefish