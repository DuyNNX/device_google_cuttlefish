/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include "host/frontend/webrtc/libclient/connection_controller.h"

#include <algorithm>
#include <vector>

#include <android-base/logging.h>

#include "host/frontend/webrtc/libcommon/audio_device.h"
#include "host/frontend/webrtc/libcommon/peer_connection_utils.h"
#include "host/frontend/webrtc/libcommon/signaling.h"

namespace cuttlefish {
namespace webrtc_streaming {
namespace {

// Different classes are needed because all the interfaces inherit from
// classes providing the methods AddRef and Release, needed by scoped_ptr, which
// cause ambiguity when a single class (i.e ConnectionController) implements all
// of them.
// It's safe for these classes to hold a reference to the ConnectionController
// because it owns the peer connection, so it will never be destroyed before
// these observers.
class CreateSessionDescriptionObserverIntermediate
    : public webrtc::CreateSessionDescriptionObserver {
 public:
  CreateSessionDescriptionObserverIntermediate(ConnectionController& controller)
      : controller_(controller) {}

  void OnSuccess(webrtc::SessionDescriptionInterface* desc) override {
    controller_.OnCreateSDPSuccess(desc);
  }
  void OnFailure(webrtc::RTCError error) override {
    controller_.OnCreateSDPFailure(error);
  }

 private:
  ConnectionController& controller_;
};

class SetSessionDescriptionObserverIntermediate
    : public webrtc::SetSessionDescriptionObserver {
 public:
  SetSessionDescriptionObserverIntermediate(ConnectionController& controller)
      : controller_(controller) {}

  void OnSuccess() override { controller_.OnSetLocalDescriptionSuccess(); }
  void OnFailure(webrtc::RTCError error) override {
    controller_.OnSetLocalDescriptionFailure(error);
  }

 private:
  ConnectionController& controller_;
};

class SetRemoteDescriptionObserverIntermediate
    : public webrtc::SetRemoteDescriptionObserverInterface {
 public:
  SetRemoteDescriptionObserverIntermediate(ConnectionController& controller)
      : controller_(controller) {}

  void OnSetRemoteDescriptionComplete(webrtc::RTCError error) override {
    controller_.OnSetRemoteDescriptionComplete(error);
  }

 private:
  ConnectionController& controller_;
};

}  // namespace

Result<std::unique_ptr<ConnectionController>> ConnectionController::Create(
    DeviceSignalingHandler& sig_handler) {
  std::unique_ptr<ConnectionController> controller(
      new ConnectionController(sig_handler));
  CF_EXPECT(!!controller, "Failed to instantiate ConnectionController");
  CF_EXPECT(controller->Connect());
  return controller;
}

ConnectionController::ConnectionController(DeviceSignalingHandler& sig_handler)
    : sig_handler_(sig_handler) {}

Result<void> ConnectionController::CreatePeerConnectionAndThreads() {
  // TODO find a better place for this
  rtc::LogMessage::LogToDebug(rtc::LS_ERROR);

  CHECK(!peer_connection_) << "Can't call CreatePeerConnectionAndThreads twice";
  // These should only be shared among clients if the source of the streams are
  // the same
  signal_thread_ = CF_EXPECT(CreateAndStartThread("signal_thread"),
                             "Error creating signal thread");
  network_thread_ = CF_EXPECT(CreateAndStartThread("network_thread"),
                              "Error creating network thread");
  worker_thread_ = CF_EXPECT(CreateAndStartThread("worker_thread"),
                             "Error creating worker thread");
  pc_factory_ =
      CF_EXPECT(CreatePeerConnectionFactory(
                    nullptr /*network_thread*/, nullptr /*worker_thread*/,
                    signal_thread_.get(),
                    // Have to provide a module, otherwise the default will try
                    // to open a physical audio device on the host.
                    rtc::scoped_refptr<CfAudioDeviceModule>(
                        new rtc::RefCountedObject<CfAudioDeviceModule>())),
                "Failed to create WebRTC Peer Connection Factory");

  // TODO add STUN and TURN servers
  webrtc::PeerConnectionDependencies dependencies(this);
  peer_connection_ =
      CF_EXPECT(CreatePeerConnection(pc_factory_, std::move(dependencies),
                                     {} /*servers*/),
                "Failed to create WebRTC Peer Connection");

  return {};
}

void ConnectionController::CreateOffer() {
  // No memory leak here because this is a ref counted object and the
  // peer connection immediately wraps it with a scoped_refptr
  peer_connection_->CreateOffer(AsCreateSessionDescriptionObserver(),
                                {} /*options*/);
}

Result<void> ConnectionController::Connect() {
  CF_EXPECT(CreatePeerConnectionAndThreads());
  // Start polling for signaling messages. No need to check for messages right
  // now since the device expects the client to send messages first.
  PollSignalingMessages(200 /*ms delay*/);

  SetConnectionStatus(ConnectionStatus::kPending);
  Json::Value msg;
  msg["type"] = "request-offer";
  // TODO the client is allowed to provide per connection ice servers here
  CF_EXPECT(sig_handler_.SendMessage(msg),
            "Failed to send the request-offer message to the device");
  return WaitForConnection();
}

void ConnectionController::PollSignalingMessages(uint32_t delay) {
  auto task = [this]() {
    auto result = sig_handler_.RecvMessagesNonBlocking();
    if (!result.ok()) {
      SetConnectionStatus(std::move(result).error());
    }
    auto messages = *result;
    for (const auto& msg : messages) {
      // TODO shorten
      auto result =
          cuttlefish::webrtc_streaming::HandleSignalingMessage(msg, *this);
      if (!result.ok()) {
        SetConnectionStatus(std::move(result).error());
        return;
      }
    }

    // Only the first delay is custom, after that messages are polled at regular
    // intervals. This doesn't necessarily imply network connections at the same
    // frequency because the device handler is not allowed to perform network
    // operations in the Recv call.
    // Need to keep polling indefinitely in case the other side decides to
    // renegotiate the connection.
    constexpr uint32_t kDefaultPollDelay = 500;  // 0.5s
    PollSignalingMessages(kDefaultPollDelay);
  };
  signal_thread_->PostDelayedTask(RTC_FROM_HERE, task, delay);
}

void ConnectionController::StopPollingSignalingMessages() {
  // TODO implement
  // make the polling stop and wait for it, but be careful not to wait from
  // inside the signailng thread as that leads to deadlock
}

Result<void> ConnectionController::WaitForConnection() {
  std::unique_lock<std::mutex> lock(status_mtx_);
  // Return if error, wait while it's pending otherwise
  while (true) {
    // TODO avoid the move
    auto status = CF_EXPECT(std::move(connection_status_));
    if (status != ConnectionStatus::kPending) {
      break;
    }
    status_cond_var_.wait(lock);
  }
  return {};
}

void ConnectionController::SetConnectionStatus(
    Result<ConnectionStatus> status) {
  std::lock_guard<std::mutex> lock(status_mtx_);
  connection_status_ = status;
  status_cond_var_.notify_all();
}

void ConnectionController::FailConnection(const std::string& message) {
  Json::Value reply;
  reply["type"] = "error";
  reply["error"] = message;
  sig_handler_.SendMessage(reply);
  StopPollingSignalingMessages();
  SetConnectionStatus(CF_ERR(message));
}

void ConnectionController::AddPendingIceCandidates() {
  // Add any ice candidates that arrived before the remote description
  for (auto& candidate : pending_ice_candidates_) {
    peer_connection_->AddIceCandidate(std::move(candidate),
                                      [this](webrtc::RTCError error) {
                                        if (!error.ok()) {
                                          FailConnection(error.message());
                                        }
                                      });
  }
  pending_ice_candidates_.clear();
}

Result<void> ConnectionController::OnOfferRequestMsg(
    const std::vector<webrtc::PeerConnectionInterface::IceServer>&
        ice_servers) {
  CreateOffer();
  return {};
}

Result<void> ConnectionController::OnOfferMsg(
    std::unique_ptr<webrtc::SessionDescriptionInterface> offer) {
  peer_connection_->SetRemoteDescription(std::move(offer),
                                         AsSetRemoteDescriptionObserver());
  return {};
}

Result<void> ConnectionController::OnAnswerMsg(
    std::unique_ptr<webrtc::SessionDescriptionInterface> answer) {
  peer_connection_->SetRemoteDescription(std::move(answer),
                                         AsSetRemoteDescriptionObserver());
  return {};
}

Result<void> ConnectionController::OnIceCandidateMsg(
    std::unique_ptr<webrtc::IceCandidateInterface> candidate) {
  if (peer_connection_->current_remote_description()) {
    peer_connection_->AddIceCandidate(std::move(candidate),
                                      [this](webrtc::RTCError error) {
                                        if (!error.ok()) {
                                          FailConnection(error.message());
                                        }
                                      });
  } else {
    // Store the ice candidate to be added later if it arrives before the
    // remote description. This could happen if the client uses polling
    // instead of websockets because the candidates are generated immediately
    // after the remote (offer) description is set and the events and the ajax
    // calls are asynchronous.
    pending_ice_candidates_.push_back(std::move(candidate));
  }
  return {};
}

Result<void> ConnectionController::OnErrorMsg(const std::string& msg) {
  return CF_ERR(msg);
}

void ConnectionController::OnCreateSDPSuccess(
    webrtc::SessionDescriptionInterface* desc) {
  std::string offer_str;
  desc->ToString(&offer_str);
  std::string sdp_type = desc->type();
  peer_connection_->SetLocalDescription(AsSetSessionDescriptionObserver(),
                                        desc);
  // The peer connection takes ownership of the description so it should not be
  // used after this
  desc = nullptr;

  Json::Value reply;
  reply["type"] = sdp_type;
  reply["sdp"] = offer_str;

  sig_handler_.SendMessage(reply);
}

void ConnectionController::OnCreateSDPFailure(webrtc::RTCError error) {
  FailConnection(error.message());
}

void ConnectionController::OnSetLocalDescriptionSuccess() {
  // local description set, nothing else to do
}

void ConnectionController::OnSetLocalDescriptionFailure(
    webrtc::RTCError error) {
  LOG(ERROR) << "Error setting local description: Either there is a bug in "
                "libwebrtc or the local description was (incorrectly) modified "
                "after creating it";
  FailConnection(error.message());
}

void ConnectionController::OnSetRemoteDescriptionComplete(
    webrtc::RTCError error) {
  if (!error.ok()) {
    // The remote description was rejected, can't connect to device.
    FailConnection(error.message());
    return;
  }
  AddPendingIceCandidates();
  auto remote_desc = peer_connection_->current_remote_description();
  CHECK(remote_desc) << "The remote description was just added successfully in "
                        "this thread, so it can't be nullptr";
  if (remote_desc->GetType() != webrtc::SdpType::kOffer) {
    // Only create and send answer when the remote description is an offer.
    return;
  }
  peer_connection_->CreateAnswer(AsCreateSessionDescriptionObserver(),
                                 {} /*options*/);
}

// No memory leaks with these because the peer_connection immediately wraps
// these pointers with scoped_refptr.
webrtc::CreateSessionDescriptionObserver*
ConnectionController::AsCreateSessionDescriptionObserver() {
  return new rtc::RefCountedObject<
      CreateSessionDescriptionObserverIntermediate>(*this);
}
webrtc::SetSessionDescriptionObserver*
ConnectionController::AsSetSessionDescriptionObserver() {
  return new rtc::RefCountedObject<SetSessionDescriptionObserverIntermediate>(
      *this);
}
rtc::scoped_refptr<webrtc::SetRemoteDescriptionObserverInterface>
ConnectionController::AsSetRemoteDescriptionObserver() {
  return new rtc::RefCountedObject<SetRemoteDescriptionObserverIntermediate>(
      *this);
}

void ConnectionController::Disconnect() {
  // Safe to call Close() here because this is never called from one of the
  // peer_connection_'s callbacks
  peer_connection_->Close();
}

void ConnectionController::CloseNonADBChannels() {
  // TODO implement
}

void ConnectionController::OnADBMessage(ADBMsgCallback cb) {
  // TODO implement
}

void ConnectionController::SendADBMsg(const uint8_t* msg, size_t len) {
  // TODO implement
}

// webrtc::PeerConnectionObserver methods

// Triggered when the SignalingState changed.
void ConnectionController::OnSignalingChange(
    webrtc::PeerConnectionInterface::SignalingState new_state) {
  LOG(VERBOSE) << "Signaling state changed: " << new_state;
}

// Triggered when media is received on a new stream from remote peer.
void ConnectionController::OnAddStream(
    rtc::scoped_refptr<webrtc::MediaStreamInterface> stream) {
  LOG(VERBOSE) << "Stream added: " << stream->id();
}

// Triggered when a remote peer closes a stream.
void ConnectionController::OnRemoveStream(
    rtc::scoped_refptr<webrtc::MediaStreamInterface> stream) {
  LOG(VERBOSE) << "Stream removed: " << stream->id();
}

// Triggered when a remote peer opens a data channel.
void ConnectionController::OnDataChannel(
    rtc::scoped_refptr<webrtc::DataChannelInterface> data_channel) {
  // TODO keep track of it to make it accessible to the user or call back
}

// Triggered when renegotiation is needed. For example, an ICE restart
// has begun.
void ConnectionController::OnRenegotiationNeeded() { CreateOffer(); }

// Called any time the standards-compliant IceConnectionState changes.
void ConnectionController::OnStandardizedIceConnectionChange(
    webrtc::PeerConnectionInterface::IceConnectionState new_state) {
  LOG(DEBUG) << "ICE connection state: " << new_state;
}

// Called any time the PeerConnectionState changes.
void ConnectionController::OnConnectionChange(
    webrtc::PeerConnectionInterface::PeerConnectionState new_state) {
  if (new_state == webrtc::PeerConnectionInterface::PeerConnectionState::kConnected) {
    SetConnectionStatus(ConnectionStatus::kEstablished);
  } else if (new_state == webrtc::PeerConnectionInterface::PeerConnectionState::kDisconnected) {
    SetConnectionStatus(CF_ERR("Connection disconnected"));
  } else if (new_state == webrtc::PeerConnectionInterface::PeerConnectionState::kFailed) {
    SetConnectionStatus(CF_ERR("Connection failed"));
  } else if (new_state == webrtc::PeerConnectionInterface::PeerConnectionState::kClosed) {
    SetConnectionStatus(CF_ERR("Connection closed"));
  }
}

// Called any time the IceGatheringState changes.
void ConnectionController::OnIceGatheringChange(
    webrtc::PeerConnectionInterface::IceGatheringState new_state) {
  // TODO print the state name here and other debug messages
  LOG(VERBOSE) << "ICE gathering state: " << new_state;
}

// A new ICE candidate has been gathered.
void ConnectionController::OnIceCandidate(
    const webrtc::IceCandidateInterface* candidate) {
  std::string candidate_sdp;
  candidate->ToString(&candidate_sdp);
  auto sdp_mid = candidate->sdp_mid();
  auto line_index = candidate->sdp_mline_index();

  Json::Value reply;
  reply["type"] = "ice-candidate";
  reply["mid"] = sdp_mid;
  reply["mLineIndex"] = static_cast<Json::UInt64>(line_index);
  reply["candidate"] = candidate_sdp;

  sig_handler_.SendMessage(reply);
}

// Gathering of an ICE candidate failed.
// See https://w3c.github.io/webrtc-pc/#event-icecandidateerror
// |host_candidate| is a stringified socket address.
void ConnectionController::OnIceCandidateError(
    const std::string& host_candidate, const std::string& url, int error_code,
    const std::string& error_text) {
  LOG(VERBOSE) << "Gathering of an ICE candidate (host candidate: "
               << host_candidate << ", url: " << url
               << ") failed: " << error_text;
}

// Gathering of an ICE candidate failed.
// See https://w3c.github.io/webrtc-pc/#event-icecandidateerror
void ConnectionController::OnIceCandidateError(const std::string& address,
                                               int port, const std::string& url,
                                               int error_code,
                                               const std::string& error_text) {
  LOG(VERBOSE) << "Gathering of an ICE candidate (address: " << address
               << ", port: " << port << ", url: " << url
               << ") failed: " << error_text;
}

// Ice candidates have been removed.
void ConnectionController::OnIceCandidatesRemoved(
    const std::vector<cricket::Candidate>& candidates) {
  // ignore
}

// This is called when signaling indicates a transceiver will be receiving
// media from the remote endpoint. This is fired during a call to
// SetRemoteDescription. The receiving track can be accessed by:
// ConnectionController::|transceiver->receiver()->track()| and its
// associated streams by |transceiver->receiver()->streams()|. Note: This will
// only be called if Unified Plan semantics are specified. This behavior is
// specified in section 2.2.8.2.5 of the "Set the RTCSessionDescription"
// algorithm: https://w3c.github.io/webrtc-pc/#set-description
void OnTrack(rtc::scoped_refptr<webrtc::RtpTransceiverInterface> transceiver) {
  // TODO make available to caller
}

// Called when signaling indicates that media will no longer be received on a
// track.
// With Plan B semantics, the given receiver will have been removed from the
// PeerConnection and the track muted.
// With Unified Plan semantics, the receiver will remain but the transceiver
// will have changed direction to either sendonly or inactive.
// https://w3c.github.io/webrtc-pc/#process-remote-track-removal
void ConnectionController::OnRemoveTrack(
    rtc::scoped_refptr<webrtc::RtpReceiverInterface> receiver) {
  // TODO let the caller know
}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
