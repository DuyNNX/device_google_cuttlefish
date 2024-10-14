
#pragma once

#include "common/libs/security/jcardsim_channel.h"

#include "jcardsim_interface.h"

namespace cuttlefish {

class JcardsimResponder {
 private:
  JcardsimChannel& channel_;
  JCardSimInterface& jcsInterface_;

 public:
  JcardsimResponder(JcardsimChannel& channel, JCardSimInterface& jcsInterface);

  bool ProcessMessage();
};

}  // namespace cuttlefish
