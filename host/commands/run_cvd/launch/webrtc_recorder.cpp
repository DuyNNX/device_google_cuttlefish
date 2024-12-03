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
#include "common/libs/utils/result.h"
#include "host/commands/run_cvd/launch/launch.h"
#include "webrtc_commands.pb.h"

namespace cuttlefish {

using webrtc::WebrtcCommandRequest;
using webrtc::WebrtcCommandResponse;

Result<void> WebRtcRecorder::ResultSetup() {
 LOG(DEBUG) << "Initializing the WebRTC recording sockets.";
 CF_EXPECT(SharedFD::SocketPair(AF_LOCAL, SOCK_STREAM, 0, &client_socket_,
                                &host_socket_),
           client_socket_->StrError());
 // struct timeval timeout;
 // timeout.tv_sec = 3;
 // timeout.tv_usec = 0;
 // CHECK(host_socket_->SetSockOpt(SOL_SOCKET, SO_RCVTIMEO, &timeout,
 //                                sizeof(timeout)) == 0)
 //     << "Could not set receive timeout";
 return {};
}

SharedFD WebRtcRecorder::GetClientSocket() const { return client_socket_;}

Result<void> WebRtcRecorder::SendStartRecordingCommand() const {
  WebrtcCommandRequest request;
  request.mutable_start_recording_request();
  WebrtcCommandResponse response =
      CF_EXPECT(SendCommandAndGetResponse(request));
  CF_EXPECT(response.has_start_recording_response());
  return {};
}

Result<void> WebRtcRecorder::SendStopRecordingCommand() const {
  WebrtcCommandRequest request;
  request.mutable_stop_recording_request();
  WebrtcCommandResponse response =
      CF_EXPECT(SendCommandAndGetResponse(request));
  CF_EXPECT(response.has_stop_recording_response());
  return {};
}

Result<void> WebRtcRecorder::SendSnapshotDisplayCommand(
    int display_number, const std::string& snapshot_path) const {
  WebrtcCommandRequest request;
  auto* snapshot_request = request.mutable_snapshot_display_request();
  snapshot_request->set_display_number(display_number);
  snapshot_request->set_snapshot_path(snapshot_path);
  WebrtcCommandResponse response =
      CF_EXPECT(SendCommandAndGetResponse(request));
  CF_EXPECT(response.has_snapshot_display_response());
  return {};
}

Result<WebrtcCommandResponse> WebRtcRecorder::SendCommandAndGetResponse(
    const WebrtcCommandRequest& request) const {
  std::string request_str;
  CF_EXPECT(request.SerializeToString(&request_str),
            "Failed to serialize webrtc command request.");

  CF_EXPECT(SendSizedMessage(host_socket_, request_str));

  std::optional<std::string> response_opt =
      CF_EXPECT(RecvSizedMessage(host_socket_),
                "Failed to recv webrtc command response.");

  CF_EXPECT(response_opt.has_value(), "Recv empty webrtc command response");
  const std::string response_str = std::move(response_opt.value());

  WebrtcCommandResponse response;
  CF_EXPECT(response.ParseFromString(response_str),
            "Failed to deserialize webrtc command response.");
  return response;
}

fruit::Component<WebRtcRecorder> WebRtcRecorderComponent() {
  return fruit::createComponent().addMultibinding<SetupFeature, WebRtcRecorder>();
}

}  // namespace cuttlefish
