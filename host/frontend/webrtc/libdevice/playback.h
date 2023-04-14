#ifndef CHROME_CLOUDCAST_UNGAME_WINDOWS_AUDIO_PLAYBACK_H_
#define CHROME_CLOUDCAST_UNGAME_WINDOWS_AUDIO_PLAYBACK_H_

#include "audio.pb.h"
//#include "chrome/cloudcast/proto/windows/audio.proto.h"

namespace swim {
namespace audio {

// Linux audio playback component.
// Playback is thread-safe.
class Playback {
 public:
  // Push audio buffer for playback. How the buffer is handled (queued vs.
  // pushed) depends on the implementation.
  virtual bool WriteAudioBuffer(
      const uint8_t* audio_data,
      int bits_per_sample,
      int sample_rate,
      size_t number_of_channels,
      size_t number_of_frames) = 0;
      //const wp::AudioBuffer& buffer) = 0;

  virtual ~Playback() = default;
};

}  // namespace audio
}  // namespace swim

#endif  // CHROME_CLOUDCAST_UNGAME_WINDOWS_AUDIO_PLAYBACK_H_
