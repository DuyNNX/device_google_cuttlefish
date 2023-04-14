#include "chrome/cloudcast/ungame/windows/audio/ggp_playback.h"

#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>
#include <string>
#include <utility>
#include <vector>

#include "base/logging.h"
#include "chrome/cloudcast/proto/windows/audio.proto.h"
#include "third_party/absl/status/status.h"
#include "third_party/yeti/cloud/public/ggp_c/internal_sdk/ggp_c/internal_audio_playback.h"
#include "third_party/yeti/cloud/public/ggp_c/internal_sdk/ggp_c/status.h"

namespace swim {
namespace audio {

GgpPlayback::~GgpPlayback() {}

std::unique_ptr<GgpPlayback> GgpPlayback::Create() {
  return std::make_unique<GgpPlayback>();
}

// This interprets the input string as a buffer of float samples, converts
// them to int16, and returns them in a vector.
std::vector<int16_t> convert_float32_to_int16(const std::string& str) {
  const int num_samples = str.size() / sizeof(float);
  std::vector<int16_t> output_data(num_samples);
  for (int i = 0; i < num_samples; i += 1) {
    float value_f;
    std::memcpy(&value_f, str.data() + i * sizeof(float), sizeof(float));
    float scaled = value_f * (1 << 15);
    int32_t rounded = std::round(scaled);
    int16_t clamped = std::clamp(rounded, -0x8000, 0x7FFF);
    output_data.at(i) = clamped;
  }
  return output_data;
}

absl::Status GgpPlayback::WriteAudioBuffer(
    const wp::AudioBuffer& audio_buffer) {
  const wp::AudioFormat fmt = audio_buffer.format();
  if (fmt.channel_format() != wp::AudioFormat::STEREO_INTERLEAVED) {
    return absl::InvalidArgumentError(
        absl::StrCat("Invalid channel format: ", fmt.channel_format(),
                     ". Only STEREO_INTERLEAVED is supported."));
  }
  if (fmt.samples_per_second() != 48000) {
    return absl::InvalidArgumentError(
        absl::StrCat("Invalid sample rate: ", fmt.samples_per_second(),
                     ". Only 48000 hz is supported."));
  }
  if (fmt.encoding() != wp::AudioFormat::IEEE_FLOAT_LITTLE_ENDIAN) {
    return absl::InvalidArgumentError(
        absl::StrCat("Invalid encoding: ", fmt.encoding(),
                     ". Only IEEE_FLOAT_LITTLE_ENDIAN is supported."));
  }
  if (fmt.bits_per_sample() != 32) {
    return absl::InvalidArgumentError(
        absl::StrCat("Invalid bits_per_sample: ", fmt.bits_per_sample(),
                     ". Only 32 is supported."));
  }
  // Convert to Int16 as it's the only audio format currently accepted by
  // Streamer.
  std::vector<int16_t> output_data =
      convert_float32_to_int16(audio_buffer.data());

  GgpInternalAudioFormat ggp_format;
  ggp_format.sample_rate_hz = fmt.samples_per_second();
  ggp_format.channel_format = kGgpInternalAudioChannelFormat_Stereo;
  ggp_format.sample_format = kGgpInternalAudioSampleFormat_PcmInt16LittleEndian;
  GgpStatus ggp_status;
  if (!GgpInternalSendAudioData_v1(
          std::move(output_data.data()),
          /*data_size=*/output_data.size() * sizeof(int16_t), &ggp_format,
          &ggp_status)) {
    char status_message[kGgpDefaultStatusMessageSize];
    GgpGetStatusMessage(ggp_status.message_token, status_message,
                        kGgpDefaultStatusMessageSize);
    return absl::InternalError(status_message);
  }
  return absl::OkStatus();
}

}  // namespace audio
}  // namespace swim
