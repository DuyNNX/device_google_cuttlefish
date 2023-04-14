#ifndef CHROME_CLOUDCAST_UNGAME_WINDOWS_AUDIO_GGP_PLAYBACK_H_
#define CHROME_CLOUDCAST_UNGAME_WINDOWS_AUDIO_GGP_PLAYBACK_H_

#include <cstddef>
#include <memory>

#include "chrome/cloudcast/ungame/windows/audio/playback.h"

namespace swim {

namespace audio {
// Playback is thread-safe.
class GgpPlayback : public Playback {
 public:
  static std::unique_ptr<GgpPlayback> Create();

  // Add buffer of audio to be forwarded to the internal GGP API.
  absl::Status WriteAudioBuffer(const wp::AudioBuffer& buffer) override;

  ~GgpPlayback() override;
};
}  // namespace audio
}  // namespace swim

#endif  // CHROME_CLOUDCAST_UNGAME_WINDOWS_AUDIO_GGP_PLAYBACK_H_
