
#include "jcardsim_responder.h"

#include <android-base/logging.h>
#include <keymaster/android_keymaster_messages.h>

namespace cuttlefish {

JcardsimResponder::JcardsimResponder(JcardsimChannel& channel,
                                     JCardSimInterface& jcsInterface)
    : channel_(channel), jcsInterface_(jcsInterface) {
  jcsInterface_.initialize();
}

bool JcardsimResponder::ProcessMessage() {
  auto request = channel_.ReceiveMessage();
  if (!request) {
    LOG(ERROR) << "Could not receive message";
    return false;
  }
  const uint8_t* buffer = request->payload;
  const uint8_t* end = request->payload + request->payload_size;
  std::vector<uint8_t> vec(buffer, end);
  switch (request->cmd) {
    case KM_APDU: {
      std::vector<uint8_t> resp = jcsInterface_.transmit(vec);
      return channel_.SendResponse(KM_APDU, resp);
    }
    default:
      LOG(ERROR) << "Unknown request type: " << request->cmd;
      return false;
  }
}

}  // namespace cuttlefish
