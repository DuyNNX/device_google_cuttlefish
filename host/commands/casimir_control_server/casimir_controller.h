/*
 * Copyright 2023 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#pragma once

#include <vector>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/result.h"

#include "rf_packets.h"

namespace cuttlefish {

using namespace casimir::rf;

class CasimirController {
 public:
  Result<void> Init(int casimir_rf_port);
  Result<uint16_t> Poll();
  Result<std::shared_ptr<std::vector<uint8_t>>> SendApdu(
      uint16_t receiver_id, const std::shared_ptr<std::vector<uint8_t>>& apdu);

 private:
  Result<void> Write(const RfPacketBuilder& rf_packet);
  Result<std::shared_ptr<std::vector<uint8_t>>> ReadExact(size_t size,
                                                          long timeout_ms);
  Result<std::shared_ptr<std::vector<uint8_t>>> ReadRfPacket(long timeout_ms);

 private:
  SharedFD sock_;
};

}  // namespace cuttlefish