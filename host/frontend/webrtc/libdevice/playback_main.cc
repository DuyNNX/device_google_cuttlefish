#include <math.h>

#include <chrono>  // NOLINT - using std::chrono for Windows compatibility.
#include <cmath>
#include <iostream>
#include <limits>
#include <thread>  // NOLINT - using std::thread for Windows compatibility.

#include "base/logging.h"
#include "chrome/cloudcast/proto/windows/audio.pb.h"  // NOLINT - using .pb.h for yeti/yeti compatibility.
#include "chrome/cloudcast/ungame/windows/audio/pulse_audio_playback.h"
#include "third_party/absl/flags/flag.h"

#if !defined(YETI_BAZEL)
#include "base/init_google.h"
#include "third_party/absl/log/flags.h"
#endif

const float kPi = std::acos(-1);

std::vector<uint8_t> FloatBytes(float val) {
  // gLinux uses little endian float natively.
  CHECK_EQ(sizeof(float), 4);
  uint8_t* p_byte = (uint8_t*)&val;
  return std::vector<uint8_t>{p_byte[0], p_byte[1], p_byte[2], p_byte[3]};
}

std::vector<uint8_t> SineWave(float frequency) {
  std::vector<uint8_t> data{};
  float amplitude = 0.5;
  // samples per second / cycles per second = samples per cycle
  float samples_per_cycle = swim::audio::kSampleRate / frequency;
  // radians per cycle / samples per cycle = radians per sample
  float angle_increment_per_sample = (2 * kPi) / samples_per_cycle;
  float sample_count = swim::audio::kSampleRate / 2;  // 500ms duration.
  for (int sample_i = 0; sample_i < sample_count; sample_i++) {
    float angle = std::fmod((angle_increment_per_sample * sample_i), (2 * kPi));
    float sample = amplitude * std::sin(angle);
    std::vector<uint8_t> val_bytes = FloatBytes(sample);
    for (int channel_i = 0; channel_i < swim::audio::kChannelCount;
         channel_i++) {
      data.insert(data.end(), val_bytes.begin(), val_bytes.end());
    }
  }
  return data;
}

int main(int argc, char** argv) {
#if defined(YETI_BAZEL)
  FLAGS_alsologtostderr = true;
  google::InitGoogleLogging(argv[0]);
#else
  absl::SetFlag(&FLAGS_alsologtostderr, true);
  InitGoogle(argv[0], &argc, &argv, /*remove_flags=*/true);
#endif

  LOG(INFO) << "main() in playback_main.cc";

  std::unique_ptr<swim::audio::PulseAudioPlayback> playback =
      swim::audio::PulseAudioPlayback::Create("game_audio_sink_stereo");
  int sleep_ms = 500;
  std::vector<float> melody{164.81, 277.18, 277.18, 293.66, 328.63, 185, 185,
                            185,    293.66, 277.18, 207.65, 220,    220};
  for (auto tone : melody) {
    wp::AudioBuffer audio;
    std::vector<uint8_t> raw_tone = SineWave(tone);
    audio.set_data(raw_tone.data(), raw_tone.size());
    auto status = playback->WriteAudioBuffer(audio);
    if (!status.ok()) {
      LOG(INFO) << status;
    }
    LOG(INFO) << "Sleeping for " << sleep_ms << "ms";
    std::this_thread::sleep_for(std::chrono::milliseconds(sleep_ms));
  }

  LOG(INFO) << "Press ENTER to continue... ";
  std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  return 0;
}
