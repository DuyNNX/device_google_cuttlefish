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
#include "host/frontend/webrtc/libdevice/recording_manager.h"

#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/shared_buf.h"
#include "common/libs/utils/files.h"
#include "host/frontend/webrtc/libdevice/local_recorder.h"
#include "host/libs/config/cuttlefish_config.h"

#include <atomic>
#include <list>
#include <thread>
#include <vector>
#include <rtc_base/time_utils.h>
#include <android-base/logging.h>


using cuttlefish::webrtc_streaming::LocalRecorder;

namespace cuttlefish {
namespace webrtc_streaming {

RecordingManager::RecordingManager() {
  auto cvd_config = cuttlefish::CuttlefishConfig::Get();
  auto instance = cvd_config->ForDefaultInstance();
  instance_name_ = instance.instance_name();
  recording_status_ = instance.record_screen();
  recording_directory_ = instance.PerInstancePath("recording/");
}

void RecordingManager::Run(size_t width,
                           size_t height,
                           std::shared_ptr<webrtc::VideoTrackSourceInterface> video) {
  width_ = width;
  height_ = height;
  video_ = video;

  if (recording_status_) {
    Start();
  }
}

void RecordingManager::Start() {
  if (!video_ || !width_ || !height_) {
    return;
  }

  int recording_time = rtc::TimeMillis();
  std::string  recording_path = recording_directory_ + "recording_" + instance_name_ + "_" +
                                std::to_string(recording_time) + ".webm";
  local_recorder_ = LocalRecorder::Create(recording_path);
  CHECK(local_recorder_) << "Could not create local recorder";

  LOG(INFO) << "!!!!!!! before recorder";
  local_recorder_->AddDisplay(width_, height_, video_);
  LOG(INFO) << "!!!!!!! after recorder";
}

void RecordingManager::Stop() {
  if (!local_recorder_) {
    return;
  }
  local_recorder_->Stop();
};

} // namespace webrtc_streaming
} // namespace cuttlefish
