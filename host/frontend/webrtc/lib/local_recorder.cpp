/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include "host/frontend/webrtc/lib/local_recorder.h"

#include <chrono>
#include <list>
#include <mutex>
#include <thread>
#include <vector>

#include <android-base/logging.h>
#include <api/rtp_parameters.h>
#include <api/task_queue/default_task_queue_factory.h>
#include <api/video/builtin_video_bitrate_allocator_factory.h>
#include <api/video/video_stream_encoder_create.h>
#include <api/video/video_stream_encoder_interface.h>
#include <api/video_codecs/builtin_video_encoder_factory.h>
#include <mkvmuxer/mkvmuxer.h>
#include <mkvmuxer/mkvwriter.h>
#include <system_wrappers/include/clock.h>

#include "host/frontend/webrtc/lib/video_track_source_impl.h"
#include "host/frontend/webrtc/lib/vp8only_encoder_factory.h"

namespace cuttlefish {
namespace webrtc_streaming {

class LocalRecorder::Display
    : public webrtc::EncodedImageCallback
    , public rtc::VideoSinkInterface<webrtc::VideoFrame> {
public:
  Display(LocalRecorder::Impl& impl) : impl_(impl) {}

  // VideoSinkInterface
  virtual void OnFrame(const webrtc::VideoFrame& frame) override {
    std::lock_guard queue_lock(encode_queue_mutex_);
    static int kMaxQueuedFrames = 10;
    if (encode_queue_.size() >= kMaxQueuedFrames) {
      LOG(VERBOSE) << "Dropped frame, encoder queue too long";
      return;
    }
    encode_queue_.push_back(frame);
    encoder_queue_signal_.notify_one();
  }

  void EncoderLoop() {
    while (true) {
      std::unique_ptr<webrtc::VideoFrame> frame;
      {
        std::unique_lock queue_lock(encode_queue_mutex_);
        while (encode_queue_.size() == 0) {
          encoder_queue_signal_.wait(queue_lock);
        }
        frame = std::make_unique<webrtc::VideoFrame>(
            std::move(encode_queue_.front()));
        encode_queue_.pop_front();
      }
      std::vector<webrtc::VideoFrameType> types{
        webrtc::VideoFrameType::kVideoFrameDelta};
      auto rc = video_encoder_->Encode(*frame, &types);
      if (rc != 0) {
        LOG(ERROR) << "Failed to encode frame";
      }
    }
  }

  // EncodedImageCallback
  virtual webrtc::EncodedImageCallback::Result OnEncodedImage(
      const webrtc::EncodedImage& encoded_image,
      const webrtc::CodecSpecificInfo* codec_specific_info,
      const webrtc::RTPFragmentationHeader* fragmentation) override;

  LocalRecorder::Impl& impl_;
  std::shared_ptr<VideoTrackSourceImpl> source_;
  std::unique_ptr<webrtc::VideoEncoder> video_encoder_;
  uint64_t video_track_number_;

  // TODO(schuffelen): Use a WebRTC task queue?
  std::thread encoder_thread_;
  std::condition_variable encoder_queue_signal_;
  std::mutex encode_queue_mutex_;
  std::list<webrtc::VideoFrame> encode_queue_;
};

class LocalRecorder::Impl {
public:
  mkvmuxer::MkvWriter file_writer_;
  mkvmuxer::Segment segment_;
  std::unique_ptr<VP8OnlyEncoderFactory> encoder_factory_;
  std::mutex mkv_mutex_;
  std::vector<std::unique_ptr<Display>> displays_;
};

/* static */
std::unique_ptr<LocalRecorder> LocalRecorder::Create(
    const std::string& filename) {
  std::unique_ptr<Impl> impl(new Impl());

  if (!impl->file_writer_.Open(filename.c_str())) {
    LOG(ERROR) << "Failed to open \"" << filename << "\" to write an mkv";
    return {};
  }

  if (!impl->segment_.Init(&impl->file_writer_)) {
    LOG(ERROR) << "Failed to initialize the mkvkmuxer segment";
    return {};
  }

  auto inner_encoder_factory = webrtc::CreateBuiltinVideoEncoderFactory();
  if (!inner_encoder_factory) {
    LOG(ERROR) << "Failed to create webRTC built-in video encoder factory";
    return {};
  }
  impl->encoder_factory_ =
      std::make_unique<VP8OnlyEncoderFactory>(std::move(inner_encoder_factory));

  return std::unique_ptr<LocalRecorder>(new LocalRecorder(std::move(impl)));
}

LocalRecorder::LocalRecorder(std::unique_ptr<LocalRecorder::Impl> impl)
    : impl_(std::move(impl)) {
}

LocalRecorder::~LocalRecorder() = default;

void LocalRecorder::AddDisplay(
    size_t width,
    size_t height,
    std::shared_ptr<VideoTrackSourceImpl> source) {
  std::unique_ptr<Display> display(new Display(*impl_));
  display->source_ = source;

  display->video_encoder_ =
      impl_->encoder_factory_->CreateVideoEncoder(webrtc::SdpVideoFormat("VP8"));
  if (!display->video_encoder_) {
    LOG(ERROR) << "Could not create vp8 video encoder";
    return;
  }
  auto rc =
      display->video_encoder_->RegisterEncodeCompleteCallback(display.get());
  if (rc != 0) {
    LOG(ERROR) << "Could not register encode complete callback";
    return;
  }
  source->AddOrUpdateSink(display.get(), rtc::VideoSinkWants{});

  webrtc::VideoCodec codec {};
  memset(&codec, 0, sizeof(codec));
  codec.codecType = webrtc::kVideoCodecVP8;
  codec.width = width;
  codec.height = height;
  codec.startBitrate = 1000; // kilobits/sec
  codec.maxBitrate = 2000;
  codec.minBitrate = 0;
  codec.maxFramerate = 60;
  codec.active = true;
  codec.qpMax = 56; // kDefaultMaxQp from simulcast_encoder_adapter.cc
  codec.mode = webrtc::VideoCodecMode::kScreensharing;
  codec.expect_encode_from_texture = false;
  *codec.VP8() = webrtc::VideoEncoder::GetDefaultVp8Settings();

  webrtc::VideoEncoder::Capabilities capabilities(false);
  webrtc::VideoEncoder::Settings settings(capabilities, 1, 1 << 20);

  rc = display->video_encoder_->InitEncode(&codec, settings);
  if (rc != 0) {
    LOG(ERROR) << "Failed to InitEncode";
    return;
  }

  display->encoder_thread_ = std::thread([](Display* display) {
    display->EncoderLoop();
  }, display.get());

  std::lock_guard lock(impl_->mkv_mutex_);
  display->video_track_number_ =
      impl_->segment_.AddVideoTrack(width, height, 0);
  if (display->video_track_number_ == 0) {
    LOG(ERROR) << "Failed to add video track to mkv muxer";
    return;
  }

  impl_->displays_.emplace_back(std::move(display));
}

webrtc::EncodedImageCallback::Result LocalRecorder::Display::OnEncodedImage(
    const webrtc::EncodedImage& encoded_image,
    const webrtc::CodecSpecificInfo* codec_specific_info,
    const webrtc::RTPFragmentationHeader* fragmentation) {
  LOG(ERROR) << "OnEncodedImage";
  // formerly the reverse of this logic:
  // https://cs.android.com/android/platform/superproject/+/master:external/webrtc/video/frame_encode_metadata_writer.cc;l=186;drc=master
  static auto first_timestamp = std::chrono::steady_clock::now();
  auto timestamp_diff =
      std::chrono::duration_cast<std::chrono::nanoseconds>(
          std::chrono::steady_clock::now() - first_timestamp).count();
  LOG(ERROR) << "Timestamp: " << timestamp_diff;
  std::lock_guard(impl_.mkv_mutex_);

  static bool finalized = false;

  if (finalized) {
    return webrtc::EncodedImageCallback::Result{
        webrtc::EncodedImageCallback::Result::Error::ERROR_SEND_FAILED};
  }

  static uint64_t frame_counter = 0;
  frame_counter++;
  if (frame_counter > 1000) {
    LOG(ERROR) << "Finalizing";
    impl_.segment_.Finalize();
    finalized = true;
  }

  if (finalized) {
    return webrtc::EncodedImageCallback::Result{
        webrtc::EncodedImageCallback::Result::Error::ERROR_SEND_FAILED};
  }

  bool success = impl_.segment_.AddFrame(
      encoded_image.data(),
      encoded_image.size(),
      video_track_number_,
      timestamp_diff,
      /* is_key */ false);

  webrtc::EncodedImageCallback::Result result(
      success
          ? webrtc::EncodedImageCallback::Result::Error::OK
          : webrtc::EncodedImageCallback::Result::Error::ERROR_SEND_FAILED);

  LOG(ERROR) << "Success: " << success << ", Frame number: " << frame_counter;
  if (success) {
    result.frame_id = encoded_image.Timestamp();
  }
  return result;
}

} // namespace webrtc_streaming
} // namespace cuttlefish

