#include "host/frontend/webrtc/libdevice/pulse_audio_playback.h"

#include <android-base/logging.h>
#include <pulse/pulseaudio.h>

#include <algorithm>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <thread>  // NOLINT - using std::thread for Windows compatibility.
#include <vector>


//#define CHECK(x) if(x) { }
//#include "base/logging.h"
//#include "chrome/cloudcast/proto/windows/audio.proto.h"  // NOLINT - using .pb.h for yeti/yeti compatibility.
//#include "host/frontend/webrtc/libdevice/audio/audio.proto.h"
#include "audio.pb.h"
//#include "third_party/absl/memory/memory.h"
//#include "third_party/absl/status/status.h"
//#include "third_party/absl/synchronization/mutex.h"

namespace swim {
namespace audio {
namespace {
constexpr pa_channel_map kChannelMapStereo = {
    .channels = kChannelCount,
    .map = {
        PA_CHANNEL_POSITION_FRONT_LEFT,
        PA_CHANNEL_POSITION_FRONT_RIGHT,
    }};
constexpr pa_sample_spec kStereo32BitFloatLittleEndianSpec = {
    //.format = PA_SAMPLE_FLOAT32LE,   --Bat screeches
    //.format = PA_SAMPLE_S16LE,   --Silent
    .format = PA_SAMPLE_S16BE,
    .rate = kSampleRate,
    .channels = kChannelCount,
};
constexpr pa_usec_t kDesiredPlaybackLatencyUsec = 8 * PA_USEC_PER_MSEC;
}  // namespace

PulseAudioPlayback::~PulseAudioPlayback() {
  if (pa_mainloop_ == nullptr) {
    return;
  }
  pa_threaded_mainloop_lock(pa_mainloop_);
  if (pa_stream_ != nullptr) {
    if (pa_stream_disconnect(pa_stream_) != 0) {
      LOG(INFO) << "PulseAudio stream disconnect failed: " << pa_strerror(pa_context_errno(pa_context_));
      return;
    }
    pa_stream_set_write_callback(pa_stream_, nullptr, nullptr);
    pa_stream_set_state_callback(pa_stream_, nullptr, nullptr);
    pa_stream_unref(pa_stream_);
    pa_stream_ = nullptr;
    LOG(INFO) << "Disconnected PulseAudio stream.";
  }
  if (pa_context_ != nullptr) {
    pa_context_set_state_callback(pa_context_, nullptr, nullptr);
    pa_context_disconnect(pa_context_);
    pa_context_unref(pa_context_);
    pa_context_ = nullptr;
    LOG(INFO) << "Disconnected PulseAudio context.";
  }
  pa_threaded_mainloop_unlock(pa_mainloop_);
  pa_threaded_mainloop_stop(pa_mainloop_);
  pa_threaded_mainloop_free(pa_mainloop_);
  pa_mainloop_ = nullptr;
}

std::unique_ptr<PulseAudioPlayback> PulseAudioPlayback::Create(
    std::string pa_sink_name) {
  pa_threaded_mainloop* mainloop = pa_threaded_mainloop_new();
  if (mainloop == nullptr) {
    LOG(ERROR) << "PulseAudio pa_threaded_mainloop_new failed.";
    return nullptr;
  }
  pa_mainloop_api* mainloop_api = pa_threaded_mainloop_get_api(mainloop);
  if (pa_threaded_mainloop_start(mainloop) != 0) {
    LOG(ERROR) << "PulseAudio pa_threaded_mainloop_start failed.";
    return nullptr;
  }
  pa_threaded_mainloop_lock(mainloop);
  pa_context* context = pa_context_new(mainloop_api, "swim_relay");
  if (!context) {
    LOG(ERROR) << "Failed to obtain PulseAudio context.";
    pa_threaded_mainloop_unlock(mainloop);
    return nullptr;
  }
  pa_threaded_mainloop_unlock(mainloop);
  PulseAudioPlayback* playback =
      new PulseAudioPlayback(pa_sink_name, mainloop, context);
  if (!playback->ConnectContext()) {
    return nullptr;
  }
  return std::unique_ptr<PulseAudioPlayback>(playback);
  //return absl::WrapUnique(playback);
}

bool PulseAudioPlayback::ConnectContext() {
  CHECK(pa_mainloop_);
  pa_threaded_mainloop_lock(pa_mainloop_);
  pa_context_set_state_callback(
      pa_context_,
      [](pa_context* context, void* this_playback) {
        CHECK(context);
        CHECK(this_playback)
            << "pa_context_set_state_callback function void* userdata "
            << "is nullptr, expected swim::audio::Playback*.";
        auto* playback = reinterpret_cast<PulseAudioPlayback*>(this_playback);
        CHECK(context == playback->pa_context_);
        playback->ProcessContextState();
      },
      this);
  int ret =
      pa_context_connect(pa_context_, nullptr, PA_CONTEXT_NOFLAGS, nullptr);
  if (ret != 0) {
    LOG(ERROR) << "PulseAudio context connection failed. " << "Consider running: pulseaudio -D";
    pa_threaded_mainloop_unlock(pa_mainloop_);
    return false;
  }
  pa_threaded_mainloop_unlock(pa_mainloop_);
  return true;
}

bool PulseAudioPlayback::CreateStream() {
  if (!pa_context_) {
    LOG(ERROR) << "Cannot create pa_stream without pa_context.";
    return false;
  }
  CHECK(pa_sample_spec_valid(&kStereo32BitFloatLittleEndianSpec) != 0)
      << "Invalid PulseAudio sample spec.";
  CHECK(pa_channel_map_valid(&kChannelMapStereo) != 0)
      << "Invalid PulseAudio channel mapping.";
  pa_stream_ =
      pa_stream_new(pa_context_, "swim_audio_stream",
                    &kStereo32BitFloatLittleEndianSpec, &kChannelMapStereo);
  if (pa_stream_ == nullptr) {
    LOG(ERROR) << "PulseAudio pa_stream_new failed: " << pa_strerror(pa_context_errno(pa_context_));
    return false;
  }
  LOG(INFO) << "PulseAudio pa_stream created (but not connected to sink).";
  pa_stream_set_write_callback(
      pa_stream_,
      [](pa_stream* stream, size_t nbytes, void* this_playback) {
        CHECK(stream);
        CHECK(this_playback)
            << "pa_stream_set_write_callback function void* userdata "
            << "is nullptr, expected swim::audio::Playback*.";
        auto* playback = reinterpret_cast<PulseAudioPlayback*>(this_playback);
        CHECK(stream == playback->pa_stream_);
        //VLOG(1) << "pa_stream_set_write_callback calls WriteToStream().";
        playback->WriteToStream(nbytes);
      },
      this);
  pa_stream_set_state_callback(
      pa_stream_,
      [](pa_stream* stream, void* this_playback) {
        CHECK(stream);
        CHECK(this_playback)
            << "pa_stream_set_state_callback function void* userdata "
            << "is nullptr, expected swim::audio::Playback*.";
        auto* playback = reinterpret_cast<PulseAudioPlayback*>(this_playback);
        CHECK(stream == playback->pa_stream_);
        playback->ProcessStreamState();
      },
      this);
  pa_buffer_attr buffer_attr;
  buffer_attr.fragsize = static_cast<uint32_t>(-1);
  buffer_attr.maxlength = static_cast<uint32_t>(-1);
  buffer_attr.minreq = static_cast<uint32_t>(-1);
  buffer_attr.prebuf = static_cast<uint32_t>(-1);
  buffer_attr.tlength = pa_usec_to_bytes(kDesiredPlaybackLatencyUsec,
                                         &kStereo32BitFloatLittleEndianSpec);
  if (pa_stream_connect_playback(pa_stream_, pa_sink_name_.c_str(),
                                 &buffer_attr, PA_STREAM_ADJUST_LATENCY,
                                 nullptr, nullptr) != 0) {
    LOG(ERROR) << "PulseAudio stream connection failed: " << pa_strerror(pa_context_errno(pa_context_));
    return false;
  }
  return true;
}

bool PulseAudioPlayback::WriteAudioBuffer(
    const uint8_t* audio_data,
    int bits_per_sample,
    int sample_rate,
    size_t number_of_channels,
    size_t number_of_frames) {
  // If DECODED?
  // https://source.corp.google.com/piper///depot/google3/media/webrtc/server/chameleon/lipstick/peerconnection_media.cc;l=713;bpv=1;bpt=1;rcl=523862057
    if (bits_per_sample != 16) {
      LOG(ERROR) << "Unexpected bits per audio sample: " << bits_per_sample;
      return false;
    }

    if (number_of_frames != sample_rate / 100) {
      LOG(ERROR) << "Unexpected frame size (different from 10ms): " << number_of_frames << "@" << sample_rate << "hz";
      return false;
    }

    int data_size =
        (bits_per_sample / 8) * number_of_channels * number_of_frames;

    LOG(INFO) << audio_data[0] << "-" << audio_data[1];
    buffer_.insert(buffer_.end(), audio_data, audio_data + data_size);
    /*auto frame = make_unique<StreamEvent>();
    auto* audio = frame->mutable_decoded_audio_frame();
    audio->set_data(absl::string_view(reinterpret_cast<const char*>(audio_data),
                                      data_size));

    audio->set_playout_time_ms(rtc::TimeMillis());
    auto* header = audio->mutable_pcm_header();
    header->set_sample_rate(sample_rate);
    header->set_channels(number_of_channels);
    header->set_frame_size(sample_rate / 100);

    writer_->WriteUnlessCancelled(std::move(frame));
    */

  // If ENCODED?

    //const wp::AudioBuffer& audio_buffer) {
  //absl::MutexLock lock(&mutex_);
  //buffer_.insert(buffer_.end(), audio_buffer.data().begin(), audio_buffer.data().end());
  return true;
}

void PulseAudioPlayback::WriteToStream(size_t num_requested_bytes) {
  //absl::MutexLock lock(&mutex_);
  void* stream_buffer = nullptr;
  // Pass number of bytes provided to the write callback into
  // pa_stream_begin_write(). It will return a size equal or smaller.
  size_t stream_buffer_size = num_requested_bytes;
  if (pa_stream_begin_write(pa_stream_, &stream_buffer, &stream_buffer_size) !=
      0) {
    LOG(ERROR) << "PulseAudio pa_stream_begin_write() failed: " << pa_strerror(pa_context_errno(pa_context_));
    return;
  }
  size_t copy_byte_size = std::min(buffer_.size(), stream_buffer_size);
  //VLOG(1) << "copy_byte_size=" << copy_byte_size;
  memcpy(stream_buffer, buffer_.data(), copy_byte_size);
  // TODO(b/222231829): Investigate if pa_stream_write can use copy_byte_size.
  // The documentation does not require filling the entire memory area.
  // However audio would not render without passing back stream_buffer_size to
  // pa_stream_write, and so the remainder is memset to 0.
  if (copy_byte_size < stream_buffer_size) {
    size_t leftover_size = stream_buffer_size - copy_byte_size;
    memset(reinterpret_cast<uint8_t*>(stream_buffer) + copy_byte_size, 0,
           leftover_size);
  }
  if (pa_stream_write(pa_stream_, stream_buffer, stream_buffer_size, nullptr, 0,
                      PA_SEEK_RELATIVE) != 0) {
    LOG(ERROR) << "PulseAudio pa_stream_write() failed: " << pa_strerror(pa_context_errno(pa_context_));
    return;
  }
  std::vector<uint8_t>(buffer_.begin() + copy_byte_size, buffer_.end())
      .swap(buffer_);
}

void PulseAudioPlayback::ProcessContextState() {
  pa_context_state_t state = pa_context_get_state(pa_context_);
  switch (state) {
    case PA_CONTEXT_FAILED: {
      LOG(INFO) << "PulseAudio context: PA_CONTEXT_FAILED.";
      break;
    }
    case PA_CONTEXT_TERMINATED: {
      LOG(INFO) << "PulseAudio context: PA_CONTEXT_TERMINATED.";
      break;
    }
    case PA_CONTEXT_READY: {
      LOG(INFO) << "PulseAudio context: PA_CONTEXT_READY.";
      if (!CreateStream()) {
        LOG(WARNING) << "Audio stream not created after pa_context was ready. " << "Expected only when no suitable audio endpoint is available.";
      }
      break;
    }
    case PA_CONTEXT_UNCONNECTED: {
      LOG(INFO) << "PulseAudio context: PA_CONTEXT_UNCONNECTED";
      break;
    }
    case PA_CONTEXT_CONNECTING: {
      LOG(INFO) << "PulseAudio context: PA_CONTEXT_CONNECTING";
      break;
    }
    case PA_CONTEXT_AUTHORIZING: {
      LOG(INFO) << "PulseAudio context: PA_CONTEXT_AUTHORIZING";
      break;
    }
    case PA_CONTEXT_SETTING_NAME: {
      LOG(INFO) << "PulseAudio context: PA_CONTEXT_SETTING_NAME";
      break;
    }
    default: {
      LOG(INFO) << "Unrecognized pa_context_state_t: " << state;
    }
  }
}

void PulseAudioPlayback::ProcessStreamState() {
  pa_stream_state_t state = pa_stream_get_state(pa_stream_);
  switch (state) {
    case PA_STREAM_UNCONNECTED: {
      LOG(INFO) << "PulseAudio stream: PA_STREAM_UNCONNECTED";
      break;
    }
    case PA_STREAM_CREATING: {
      LOG(INFO) << "PulseAudio stream: PA_STREAM_CREATING";
      break;
    }
    case PA_STREAM_READY: {
      LOG(INFO) << "PulseAudio stream: PA_STREAM_READY";
      // Without writing to the stream once, the write callback never occurs.
      // This is useful because it immediately starts draining the buffer.
      // For number of bytes to write, pass in our target buffer size.
      WriteToStream(pa_usec_to_bytes(kDesiredPlaybackLatencyUsec,
                                     &kStereo32BitFloatLittleEndianSpec));
      break;
    }
    case PA_STREAM_FAILED: {
      LOG(ERROR) << "PulseAudio stream: PA_STREAM_FAILED: " << pa_strerror(pa_context_errno(pa_context_));
      break;
    }
    case PA_STREAM_TERMINATED: {
      LOG(INFO) << "PulseAudio stream: PA_STREAM_TERMINATED: " << pa_strerror(pa_context_errno(pa_context_));
      break;
    }
    default: {
      LOG(INFO) << "Unrecognized pa_stream_state_t: " << state;
    }
  }
}

}  // namespace audio
}  // namespace swim
