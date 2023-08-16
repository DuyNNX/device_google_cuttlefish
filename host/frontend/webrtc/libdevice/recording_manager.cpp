/*
 * Copyright (C) 2023 The Android Open Source Project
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
#include "host/frontend/webrtc/libdevice/recording_manager.h"

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/files.h"
#include "host/frontend/webrtc/libdevice/local_recorder.h"
#include "host/libs/config/cuttlefish_config.h"

#include <android-base/logging.h>
#include <rtc_base/time_utils.h>
#include <atomic>
#include <list>
#include <thread>
#include <vector>

using cuttlefish::webrtc_streaming::LocalRecorder;

namespace cuttlefish {
namespace webrtc_streaming {

RecordingManager::RecordingManager() {
  auto cvd_config = cuttlefish::CuttlefishConfig::Get();
  auto instance = cvd_config->ForDefaultInstance();
  instance_name_ = instance.instance_name();
  recording_flag_ = instance.record_screen();
  recording_directory_ = instance.PerInstancePath("recording/");
  recording_status_ = false;
}

void RecordingManager::Run(
    size_t width, size_t height,
    std::shared_ptr<webrtc::VideoTrackSourceInterface> video,
    const std::string& label) {
  width_ = width;
  height_ = height;
  video_ = video;
  label_ = label;

  if (recording_flag_) {
    Start();
  }
}

void RecordingManager::Start() {
  if (!video_ || !width_ || !height_) {
    return;
  }

  if (recording_status_) {
    LOG(INFO) << "Video recording has been started! ";
    return;
  }

  int recording_time = rtc::TimeMillis();
  std::string recording_path = recording_directory_ + "recording_" +
                               instance_name_ + "_" +
                               std::to_string(recording_time) + ".webm";
  local_recorder_ = LocalRecorder::Create(recording_path);
  CHECK(local_recorder_) << "Could not create local recorder";

  LOG(INFO) << "!!!!!!! before recorder add display";
  local_recorder_->AddDisplay(label_, width_, height_, video_);
  LOG(INFO) << "!!!!!!! after recorder add display";
  recording_status_ = true;
}

void RecordingManager::Stop() {
  if (!local_recorder_) {
    LOG(INFO) << "Recording manager is not started, do noting in Stop.";
    return;
  }
  local_recorder_->Stop();
};

void RecordingManager::Pause() {
  if (!local_recorder_) {
    LOG(INFO) << "Recording manager is not started, do noting in Pause.";
    return;
  }
  if (!recording_status_) {
    LOG(INFO) << "Video recording is not started, do noting in Pause.";
    return;
  }
  local_recorder_->Pause();
  recording_status_ = false;
};

}  // namespace webrtc_streaming
}  // namespace cuttlefish
