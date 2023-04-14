#ifndef CHROME_CLOUDCAST_UNGAME_WINDOWS_AUDIO_PULSE_AUDIO_PLAYBACK_H_
#define CHROME_CLOUDCAST_UNGAME_WINDOWS_AUDIO_PULSE_AUDIO_PLAYBACK_H_

#include <pulse/pulseaudio.h>

#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <thread>  // NOLINT - using std::thread for Windows compatibility.
#include <vector>

//#include "base/logging.h"
#include "playback.h"
#include "audio.pb.h"
//#include "host/frontend/webrtc/libdevice/audio/audio.pb.h"
//#include "audio.h"
//#include "playback.h"
//#include "host/frontend/webrtc/libdevice/audio/playback.h"
//#include "third_party/absl/synchronization/mutex.h"

namespace swim {
namespace audio {

// SWIM Audio Device uses 48kHz via WASAPI Loopback.
inline constexpr size_t kSampleRate = 48000;
inline constexpr size_t kChannelCount = 2;
// Stereo 32-bit 48 kHz.
inline constexpr size_t kExpectedAudioBytesPerSecond =
    4 * kChannelCount * kSampleRate;

// Linux audio playback component.
//
// Order of events:
// 1. PulseAudio pa_context connects to server deamon.
// 2. PulseAudio pa_stream is connected to audio endpoint.
// 3a. Caller sends audio via Playback::EnqueueAudioBuffer.
// 3b. Playback writes buffer to PulseAudio pa_stream.
//     3a and 3b wait on mutex to modify the buffer.
//
// Playback is thread-safe.
class PulseAudioPlayback : public Playback {
 public:
  // Creates and returns a Playback with connection to the default PulseAudio
  // server and a stream connected to the given pa_device_name_ sink.
  //
  // The pa_device_name is passed to pa_stream_connect_playback.
  //
  // Returns a null value if initialization fails, such as failure to connect
  // to a PulseAudio server.
  static std::unique_ptr<PulseAudioPlayback> Create(std::string pa_sink_name);

  // Enqueue audio to play in FIFO manner.
  //
  // Blocks while previously buffered audio is being written to pa_stream.
  bool WriteAudioBuffer(
      const uint8_t* audio_data,
      int bits_per_sample,
      int sample_rate,
      size_t number_of_channels,
      size_t number_of_frames);
      //const wp::AudioBuffer& buffer) override;

  // Disconnects from PulseAudio.
  ~PulseAudioPlayback() override;

 private:
  // Private constructor used in the factory Playback::Create.
  // The pa_stream* is intentionally not passed here because it
  // is initialized via asynchronous callbacks.
  PulseAudioPlayback(std::string pa_sink_name, pa_threaded_mainloop* mainloop,
                     pa_context* context)
      : pa_sink_name_(pa_sink_name),
        pa_mainloop_(mainloop),
        pa_context_(context) {}
  bool ConnectContext();
  void ProcessContextState();
  bool CreateStream();
  void ProcessStreamState();
  void WriteToStream(size_t num_requested_bytes);

  std::string pa_sink_name_;
  //absl::Mutex mutex_;
  //std::vector<uint8_t> buffer_ ABSL_GUARDED_BY(mutex_);
  std::vector<uint8_t> buffer_;

  pa_threaded_mainloop* pa_mainloop_ = nullptr;
  pa_context* pa_context_ = nullptr;
  pa_stream* pa_stream_ = nullptr;
};

}  // namespace audio
}  // namespace swim

#endif  // CHROME_CLOUDCAST_UNGAME_WINDOWS_AUDIO_PULSE_AUDIO_PLAYBACK_H_
