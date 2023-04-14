#include "chrome/cloudcast/ungame/windows/audio/ggp_playback.h"

#include <vector>

#include "chrome/cloudcast/proto/windows/audio.proto.h"
#include "testing/base/public/gmock.h"
#include "testing/base/public/gunit.h"
#include "third_party/yeti/cloud/public/ggp_c/internal_sdk/ggp_c/internal_audio_playback.h"
#include "third_party/yeti/cloud/public/ggp_c/internal_sdk/ggp_c/types.h"

// Mocks for libggp symbols used by GgpPlayback. For the test we don't link
// with the full libggp library. Instead, we provide the symbols GgpPlayback
// refers to.
extern "C" {

// A bit hacky, but this mock validates the values passed to ggp.
// TODO(b/242627736): Wrap ggp methods in a ggp_api class and use mocks instead.
GgpBool GgpInternalSendAudioData_v1(const void* data, int64_t data_size,
                                    const GgpInternalAudioFormat* format,
                                    GgpStatus* out_status) {
  EXPECT_EQ(48000, format->sample_rate_hz);
  EXPECT_EQ(kGgpInternalAudioChannelFormat_Stereo, format->channel_format);
  EXPECT_EQ(kGgpInternalAudioSampleFormat_PcmInt16LittleEndian,
            format->sample_format);
  const int16_t* data_int = reinterpret_cast<const int16_t*>(data);
  std::vector<int16_t> actual_values(data_int,
                                     data_int + (data_size / sizeof(int16_t)));
  const std::vector<int16_t> kExpectedAudioSamples = {-32768, -16384, 0, 16384,
                                                      32767};
  EXPECT_THAT(actual_values, testing::ContainerEq(kExpectedAudioSamples));
  return kGgpTrue;
}

int64_t GgpGetStatusMessage_v1(GgpStatusMessageToken, char* out_message,
                               int64_t /*message_size*/) {
  out_message[0] = '\0';
  return 1;
}
}

namespace {

using ::testing::status::StatusIs;

wp::AudioFormat GetValidFormat() {
  wp::AudioFormat fmt;
  fmt.set_channel_format(wp::AudioFormat::STEREO_INTERLEAVED);
  fmt.set_encoding(wp::AudioFormat::IEEE_FLOAT_LITTLE_ENDIAN);
  fmt.set_bits_per_sample(32);
  fmt.set_samples_per_second(48000);
  return fmt;
}

TEST(GgpPlaybackTest, InvalidChannelFormatFails) {
  auto ggp_playback = swim::audio::GgpPlayback::Create();
  wp::AudioBuffer buffer;
  std::vector<float> data = {-1.f, -0.5f, 0.f, 0.5f, 1.f};
  buffer.set_data(data.data(), data.size() * sizeof(float));
  *buffer.mutable_format() = GetValidFormat();

  // Intentionally set bad channel format.
  buffer.mutable_format()->set_channel_format(
      wp::AudioFormat::UNSPECIFIED_CHANNEL_FORMAT);
  EXPECT_THAT(ggp_playback->WriteAudioBuffer(buffer),
              StatusIs(absl::StatusCode::kInvalidArgument,
                       "Invalid channel format: 0. Only "
                       "STEREO_INTERLEAVED is supported."));
}

TEST(GgpPlaybackTest, InvalidSampleRateFails) {
  auto ggp_playback = swim::audio::GgpPlayback::Create();
  wp::AudioBuffer buffer;
  std::vector<float> data = {-1.f, -0.5f, 0.f, 0.5f, 1.f};
  buffer.set_data(data.data(), data.size() * sizeof(float));
  *buffer.mutable_format() = GetValidFormat();

  // Intentionally set bad sample rate.
  buffer.mutable_format()->set_samples_per_second(44100);
  EXPECT_THAT(ggp_playback->WriteAudioBuffer(buffer),
              StatusIs(absl::StatusCode::kInvalidArgument,
                       "Invalid sample rate: 44100. Only "
                       "48000 hz is supported."));
}

TEST(GgpPlaybackTest, InvalidBitsPerSampleFails) {
  auto ggp_playback = swim::audio::GgpPlayback::Create();
  wp::AudioBuffer buffer;
  std::vector<float> data = {-1.f, -0.5f, 0.f, 0.5f, 1.f};
  buffer.set_data(data.data(), data.size() * sizeof(float));
  *buffer.mutable_format() = GetValidFormat();

  // Intentionally set bad bit depth.
  buffer.mutable_format()->set_bits_per_sample(24);
  EXPECT_THAT(ggp_playback->WriteAudioBuffer(buffer),
              StatusIs(absl::StatusCode::kInvalidArgument,
                       "Invalid bits_per_sample: 24. Only 32 is supported."));
}

TEST(GgpPlaybackTest, InvalidEncodingFails) {
  auto ggp_playback = swim::audio::GgpPlayback::Create();
  wp::AudioBuffer buffer;
  std::vector<float> data = {-1.f, -0.5f, 0.f, 0.5f, 1.f};
  buffer.set_data(data.data(), data.size() * sizeof(float));
  *buffer.mutable_format() = GetValidFormat();

  // Intentionally set bad encoding.
  buffer.mutable_format()->set_encoding(wp::AudioFormat::UNSPECIFIED_ENCODING);
  EXPECT_THAT(
      ggp_playback->WriteAudioBuffer(buffer),
      StatusIs(
          absl::StatusCode::kInvalidArgument,
          "Invalid encoding: 0. Only IEEE_FLOAT_LITTLE_ENDIAN is supported."));
}

TEST(GgpPlaybackTest, ValidInputSucceeds) {
  auto ggp_playback = swim::audio::GgpPlayback::Create();
  wp::AudioBuffer buffer;
  *buffer.mutable_format() = GetValidFormat();
  std::vector<float> data = {-1.f, -0.5f, 0.f, 0.5f, 1.f};
  buffer.set_data(data.data(), data.size() * sizeof(float));
  EXPECT_OK(ggp_playback->WriteAudioBuffer(buffer));
}

}  // namespace
