//
// Copyright (C) 2020 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include "host/libs/audio_connector/commands.h"

#include <android-base/logging.h>

#include "host/libs/audio_connector/shm_layout.h"

namespace cuttlefish {

Command::~Command() {
  CHECK(replied_) << "A command of type " << static_cast<uint32_t>(type())
                  << " went out of scope without reply";
}

StreamInfoCommand::StreamInfoCommand(const virtio_snd_query_info* query,
                                     virtio_snd_pcm_info* pcm_info)
    : InfoCommand(CommandType::StreamInfo, query, pcm_info) {}

void StreamInfoCommand::Reply(const std::vector<virtio_snd_pcm_info>& reply) {
  CHECK(reply.size() == count()) << "Returned unmatching info count";

  for (int i = 0; i < reply.size(); ++i) {
    info_reply()[i].hdr.hda_fn_nid = reply[i].hdr.hda_fn_nid;
    info_reply()[i].features = reply[i].features;
    info_reply()[i].formats = reply[i].formats;
    info_reply()[i].rates = reply[i].rates;
    info_reply()[i].direction = reply[i].direction;
    info_reply()[i].channels_min = reply[i].channels_min;
    info_reply()[i].channels_max = reply[i].channels_max;
    // pcm_info[i].padding = {0, 0, 0, 0, 0};
  }
  MarkReplied();
}

StreamControlCommand::StreamControlCommand(CommandType type, uint32_t stream_id)
    : Command(type), stream_id_(stream_id) {}

void StreamControlCommand::Reply() {
  // These commands don't expect a reply, this method just forces
  // acknowledgement of the command.
  MarkReplied();
}

StreamSetParamsCommand::StreamSetParamsCommand(
    uint32_t stream_id, uint32_t buffer_bytes, uint32_t period_bytes,
    uint32_t features, uint8_t channels, uint8_t format, uint8_t rate)
    : StreamControlCommand(CommandType::StreamSetParams, stream_id),
      buffer_bytes_(buffer_bytes),
      period_bytes_(period_bytes),
      features_(features),
      channels_(channels),
      format_(format),
      rate_(rate) {}

}  // namespace cuttlefish