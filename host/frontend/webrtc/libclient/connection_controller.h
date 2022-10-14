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

#pragma once

#include <condition_variable>
#include <memory>
#include <mutex>

// TODO check includes in every file
#include <api/peer_connection_interface.h>
#include <json/json.h>

#include "common/libs/utils/result.h"
#include "host/frontend/webrtc/libcommon/device_signaling_handler.h"
#include "host/frontend/webrtc/libcommon/signaling.h"

namespace cuttlefish {
namespace webrtc_streaming {

// TODO this is repeated, remove when using observer
using ADBMsgCallback = std::function<void(const uint8_t*, size_t)>;

class ConnectionController
    : public webrtc::PeerConnectionObserver,
      public SignalingObserver {
 public:
  static Result<std::unique_ptr<ConnectionController>> Create(
      DeviceSignalingHandler& sig_handler);

  // TODO figure out deletion order and avoid deadlocks!!
  ~ConnectionController() override = default;

  Result<void> Connect();
  void Disconnect();
  void CloseNonADBChannels();
  // TODO consider registering an observer at creation time instead, the main
  // reason is that the callback should be in place before any messages are
  // received (so before connecting) although for the ADB connection this is not
  // that important
  void OnADBMessage(ADBMsgCallback cb);
  void SendADBMsg(const uint8_t* msg, size_t len);

  void OnCreateSDPSuccess(webrtc::SessionDescriptionInterface* desc);
  void OnCreateSDPFailure(webrtc::RTCError error);
  void OnSetLocalDescriptionSuccess();
  void OnSetLocalDescriptionFailure(webrtc::RTCError error);
  void OnSetRemoteDescriptionComplete(webrtc::RTCError error);

  // Signaling observer implementation
  Result<void> OnOfferRequestMsg(
      const std::vector<webrtc::PeerConnectionInterface::IceServer>&
          ice_servers) override;
  Result<void> OnOfferMsg(
      std::unique_ptr<webrtc::SessionDescriptionInterface> offer) override;
  Result<void> OnAnswerMsg(
      std::unique_ptr<webrtc::SessionDescriptionInterface> offer) override;
  Result<void> OnIceCandidateMsg(
      std::unique_ptr<webrtc::IceCandidateInterface> ice_candidate) override;
  Result<void> OnErrorMsg(const std::string& msg) override;

  // webrtc::PeerConnectionObserver methods
  void OnSignalingChange(
      webrtc::PeerConnectionInterface::SignalingState new_state) override;
  void OnAddStream(
      rtc::scoped_refptr<webrtc::MediaStreamInterface> stream) override;
  void OnRemoveStream(
      rtc::scoped_refptr<webrtc::MediaStreamInterface> stream) override;
  void OnDataChannel(
      rtc::scoped_refptr<webrtc::DataChannelInterface> data_channel) override;
  void OnRenegotiationNeeded() override;
  void OnStandardizedIceConnectionChange(
      webrtc::PeerConnectionInterface::IceConnectionState new_state) override;
  void OnConnectionChange(
      webrtc::PeerConnectionInterface::PeerConnectionState new_state) override;
  void OnIceGatheringChange(
      webrtc::PeerConnectionInterface::IceGatheringState new_state) override;
  void OnIceCandidate(const webrtc::IceCandidateInterface* candidate) override;
  void OnIceCandidateError(const std::string& host_candidate,
                           const std::string& url, int error_code,
                           const std::string& error_text) override;
  void OnIceCandidateError(const std::string& address, int port,
                           const std::string& url, int error_code,
                           const std::string& error_text) override;
  void OnIceCandidatesRemoved(
      const std::vector<cricket::Candidate>& candidates) override;
  void OnIceConnectionReceivingChange(bool receiving) override;
  void OnIceSelectedCandidatePairChanged(
      const cricket::CandidatePairChangeEvent& event) override;
  void OnAddTrack(
      rtc::scoped_refptr<webrtc::RtpReceiverInterface> receiver,
      const std::vector<rtc::scoped_refptr<webrtc::MediaStreamInterface>>&
          streams) override;
  void OnTrack(
      rtc::scoped_refptr<webrtc::RtpTransceiverInterface> transceiver) override;
  void OnRemoveTrack(
      rtc::scoped_refptr<webrtc::RtpReceiverInterface> receiver) override;
  void OnInterestingUsage(int usage_pattern) override;

 private:
  enum class ConnectionStatus {
    kPending,
    kEstablished,
  };

  ConnectionController(DeviceSignalingHandler& sig_handler);

  // TODO add STUN and TURN servers
  Result<void> CreatePeerConnectionAndThreads();
  void CreateOffer();
  void PollSignalingMessages(uint32_t delay);
  void StopPollingSignalingMessages();
  void HandleSignalingMessage(const Json::Value& msg);
  Result<void> WaitForConnection();
  void SetConnectionStatus(Result<ConnectionStatus> status);
  void FailConnection(const std::string& message);
  void AddPendingIceCandidates();

  webrtc::CreateSessionDescriptionObserver*
  AsCreateSessionDescriptionObserver();
  webrtc::SetSessionDescriptionObserver*
  AsSetSessionDescriptionObserver();
  rtc::scoped_refptr<webrtc::SetRemoteDescriptionObserverInterface>
  AsSetRemoteDescriptionObserver();

  DeviceSignalingHandler& sig_handler_;

  std::unique_ptr<rtc::Thread> signal_thread_;
  std::unique_ptr<rtc::Thread> network_thread_;
  std::unique_ptr<rtc::Thread> worker_thread_;
  rtc::scoped_refptr<webrtc::PeerConnectionInterface> peer_connection_;
  rtc::scoped_refptr<webrtc::PeerConnectionFactoryInterface> pc_factory_;
  std::vector<std::unique_ptr<webrtc::IceCandidateInterface>>
      pending_ice_candidates_;

  // To await for a connection to be established:
  std::mutex status_mtx_;
  std::condition_variable status_cond_var_;
  Result<ConnectionStatus> connection_status_;
};

}  // namespace webrtc_streaming
}  // namespace cuttlefish
