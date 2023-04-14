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

#include "host/frontend/webrtc/libdevice/audio_track_source_impl.h"
#include "host/frontend/webrtc/libdevice/pulse_audio_playback.h"
#include "audio.pb.h"

#include <android-base/logging.h>

namespace cuttlefish {
namespace webrtc_streaming {

void AudioTrackSourceImpl::SetVolume(double volume) {
  std::lock_guard<std::mutex> lock(observers_mutex_);
  for (auto observer : audio_observers_) {
    observer->OnSetVolume(volume);
  }
}

void AudioTrackSourceImpl::RegisterAudioObserver(AudioObserver* observer) {
  std::lock_guard<std::mutex> lock(observers_mutex_);
  audio_observers_.insert(observer);
}
void AudioTrackSourceImpl::UnregisterAudioObserver(AudioObserver* observer) {
  std::lock_guard<std::mutex> lock(observers_mutex_);
  audio_observers_.erase(observer);
}

void AudioTrackSourceImpl::AddSink(webrtc::AudioTrackSinkInterface* sink) {
  std::lock_guard<std::mutex> lock(sinks_mutex_);
  sinks_.insert(sink);
}

void AudioTrackSourceImpl::RemoveSink(webrtc::AudioTrackSinkInterface* sink) {
  std::lock_guard<std::mutex> lock(sinks_mutex_);
  sinks_.erase(sink);
}

const cricket::AudioOptions AudioTrackSourceImpl::options() const {
  return cricket::AudioOptions();
}

static std::unique_ptr<swim::audio::PulseAudioPlayback> playback = nullptr;
void AudioTrackSourceImpl::OnFrame(std::shared_ptr<AudioFrameBuffer> frame,
                                   int64_t timestamp_ms) {
    std::lock_guard<std::mutex> lock(sinks_mutex_);
    for (auto sink : sinks_) {
      sink->OnData(frame->data(), frame->bits_per_sample(),
                   frame->sample_rate(), frame->channels(), frame->frames(),
                   timestamp_ms);
    }

    if (!playback) {
      playback = swim::audio::PulseAudioPlayback::Create("game_audio_sink_stereo");
      LOG(INFO) << "frame->bits_per_sample(), frame->sample_rate(), frame->channels(), frame->frames()";
      LOG(INFO) << frame->bits_per_sample() << ", " << frame->sample_rate() << ", " << frame->channels() << ", " << frame->frames();
    }

    //wp::AudioFormat format;

    //std::unique_ptr<swim::audio::PulseAudioPlayback> playback = nullptr;
    //wp::AudioBuffer buffer;
    //auto format = buffer.mutable_format();
    //format->set_encoding(wp::AudioFormat::Encoding::PCM_SINT_LITTLE_ENDIAN);
    //format->set_channel_format(wp::AudioFormat::ChannelFormat::STEREO_INTERLEAVED);
    //format->set_samples_per_second(44100);
    //format->set_bits_per_sample(32);
    //buffer.set_format(format);

    //buffer.set_data(reinterpret_cast<const char*>(frame->data()));

    //bool result = playback->WriteAudioBuffer(buffer);
    bool result = playback->WriteAudioBuffer(frame->data(), frame->bits_per_sample(),
                   frame->sample_rate(), frame->channels(), frame->frames());
    if (!result) {
      exit(0);
    }
}

AudioTrackSourceImpl::SourceState AudioTrackSourceImpl::state() const {
  return SourceState::kLive;
}

bool AudioTrackSourceImpl::remote() const { return false; }

void AudioTrackSourceImpl::RegisterObserver(
    webrtc::ObserverInterface* /*observer*/) {}

void AudioTrackSourceImpl::UnregisterObserver(
    webrtc::ObserverInterface* /*observer*/) {}

}  // namespace webrtc_streaming
}  // namespace cuttlefish
