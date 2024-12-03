/*
 * Copyright (C) 2024 The Android Open Source Project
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

#pragma once

#include <future>
#include <mutex>
#include <unordered_set>

#include <fmt/format.h>
#include <rtc_base/time_utils.h>

#include "host/libs/screen_connector/screen_connector.h"

namespace cuttlefish {

class SnapshotHandler {
 public:
  SnapshotHandler() = default;
  ~SnapshotHandler() = default;

  Result<void> Snapshot(std::uint32_t display_number,
                        const std::string& snapshot_path);

  void OnFrame(std::uint32_t display_number, std::uint32_t frame_width,
               std::uint32_t frame_height, std::uint32_t frame_fourcc_format,
               std::uint32_t frame_stride_bytes, std::uint8_t* frame_pixels);

 private:
  struct PendingSnapshot {
    std::string path;
    std::unique_ptr<std::promise<Result<void>>> finished_promise;
  };
  std::mutex pending_snapshot_displays_mutex_;
  std::unordered_map<std::uint32_t, PendingSnapshot> pending_snapshot_displays_;
};

}  // namespace cuttlefish
