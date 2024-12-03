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

#include "host/frontend/webrtc/snapshot_handler.h"

#include <filesystem>
#include <fstream>

#include "webp/encode.h"

namespace cuttlefish {
namespace {

bool SaveToFile(const std::string& path, const size_t size,
                const uint8_t* bytes) {
  std::ofstream ofs(path);
  if (!ofs.is_open()) {
    return false;
  }
  ofs.write(reinterpret_cast<const char*>(bytes), size);
  return !ofs.fail();
}

}  // namespace

Result<void> SnapshotHandler::Snapshot(std::uint32_t display_number,
                                       const std::string& path) {
  auto snapshot_finished_promise =
      std::make_unique<std::promise<Result<void>>>();
  auto snapshot_finished_future =
      snapshot_finished_promise->get_future().share();

  {
    std::lock_guard<std::mutex> lock(pending_snapshot_displays_mutex_);

    auto [it, inserted] =
        pending_snapshot_displays_.emplace(display_number, PendingSnapshot{});
    if (!inserted) {
      return CF_ERR("Snapshot already pending for display " << display_number);
    }

    auto& pending_snapshot = it->second;
    pending_snapshot.path = path;
    pending_snapshot.finished_promise = std::move(snapshot_finished_promise);
  }

  static constexpr const int kSnapshotTimeoutSeconds = 5;
  auto result = snapshot_finished_future.wait_for(
      std::chrono::seconds(kSnapshotTimeoutSeconds));
  CF_EXPECT(result == std::future_status::ready,
            "Failed to get snapshot from webrtc display handler within "
                << kSnapshotTimeoutSeconds << " seconds.");

  return snapshot_finished_future.get();
}

void SnapshotHandler::OnFrame(std::uint32_t display_number,
                              std::uint32_t frame_width,
                              std::uint32_t frame_height,
                              std::uint32_t frame_fourcc_format,
                              std::uint32_t frame_stride_bytes,
                              std::uint8_t* frame_pixels) {
  std::string snapshot_path;
  std::unique_ptr<std::promise<Result<void>>> snapshot_finished_promise;

  {
    std::lock_guard<std::mutex> lock(pending_snapshot_displays_mutex_);

    auto pending_snapshot_it = pending_snapshot_displays_.find(display_number);
    if (pending_snapshot_it == pending_snapshot_displays_.end()) {
      return;
    }
    PendingSnapshot& pending_snapshot = pending_snapshot_it->second;

    snapshot_path = pending_snapshot.path;
    snapshot_finished_promise = std::move(pending_snapshot.finished_promise);

    pending_snapshot_displays_.erase(pending_snapshot_it);
  }

  uint8_t* encoded = nullptr;
  size_t size = WebPEncodeLosslessRGBA(frame_pixels, frame_width, frame_height,
                                       frame_stride_bytes, &encoded);
  if (size == 0) {
    LOG(ERROR) << "Failed to encode display snapshot for " << snapshot_path;
    snapshot_finished_promise->set_value(
        CF_ERR("Failed to encode display snapshot for " << snapshot_path));
    return;
  }

  const bool success = SaveToFile(snapshot_path, size, encoded);
  WebPFree(encoded);
  if (!success) {
    LOG(ERROR) << "Failed to save display snapshot to " << snapshot_path;
    snapshot_finished_promise->set_value(
        CF_ERR("Failed to save display snapshot to " << snapshot_path));
    return;
  }

  LOG(INFO) << "Saved snapshot for display " << display_number << " to "
            << snapshot_path;
  snapshot_finished_promise->set_value({});
}

}  // namespace cuttlefish
