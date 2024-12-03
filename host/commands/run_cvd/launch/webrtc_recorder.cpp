//
// Copyright (C) 2023 The Android Open Source Project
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

#include "host/commands/run_cvd/launch/webrtc_recorder.h"

#include <android-base/logging.h>
#include <fruit/fruit.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/transport/channel_sharedfd.h"
#include "common/libs/utils/result.h"
#include "host/commands/run_cvd/launch/launch.h"
#include "webrtc_commands.pb.h"

namespace cuttlefish {

using webrtc::WebrtcCommandRequest;
using webrtc::WebrtcCommandResponse;

Result<void> WebRtcRecorder::ResultSetup() {
  LOG(DEBUG) << "Initializing the WebRTC command sockets.";
  SharedFD host_socket;
  CF_EXPECT(SharedFD::SocketPair(AF_LOCAL, SOCK_STREAM, 0, &client_socket_,
                                 &host_socket),
            client_socket_->StrError());

  command_channel_.emplace(host_socket);
  return {};
}

SharedFD WebRtcRecorder::GetClientSocket() const { return client_socket_;}

Result<void> WebRtcRecorder::SendStartRecordingCommand() {
  CF_EXPECT(command_channel_.has_value(), "Not initailized?");
  WebrtcCommandRequest request;
  request.mutable_start_recording_request();
  WebrtcCommandResponse response =
      CF_EXPECT(command_channel_->SendCommand(request));
  CF_EXPECT(response.has_start_recording_response());
  return {};
}

Result<void> WebRtcRecorder::SendStopRecordingCommand() {
  CF_EXPECT(command_channel_.has_value(), "Not initailized?");
  WebrtcCommandRequest request;
  request.mutable_stop_recording_request();
  WebrtcCommandResponse response =
      CF_EXPECT(command_channel_->SendCommand(request));
  CF_EXPECT(response.has_stop_recording_response());
  return {};
}

Result<void> WebRtcRecorder::SendSnapshotDisplayCommand(
    int display_number, const std::string& snapshot_path) {
  CF_EXPECT(command_channel_.has_value(), "Not initailized?");
  WebrtcCommandRequest request;
  auto* snapshot_request = request.mutable_snapshot_display_request();
  snapshot_request->set_display_number(display_number);
  snapshot_request->set_snapshot_path(snapshot_path);
  WebrtcCommandResponse response =
      CF_EXPECT(command_channel_->SendCommand(request));
  CF_EXPECT(response.has_snapshot_display_response());
  return {};
}

fruit::Component<WebRtcRecorder> WebRtcRecorderComponent() {
  return fruit::createComponent().addMultibinding<SetupFeature, WebRtcRecorder>();
}

}  // namespace cuttlefish
