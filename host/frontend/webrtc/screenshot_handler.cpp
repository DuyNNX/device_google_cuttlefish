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

#include "host/frontend/webrtc/screenshot_handler.h"

#include <filesystem>
#include <fstream>

#include <android-base/file.h>
#include <webp/encode.h>

namespace cuttlefish {

Result<void> ScreenshotHandler::Screenshot(std::uint32_t display_number,
                                           const std::string& path) {
  auto screenshot_finished_promise =
      std::make_unique<std::promise<Result<void>>>();
  auto screenshot_finished_future =
      screenshot_finished_promise->get_future().share();

  {
    std::lock_guard<std::mutex> lock(pending_screenshot_displays_mutex_);

    auto [it, inserted] = pending_screenshot_displays_.emplace(
        display_number, PendingScreenshot{});
    if (!inserted) {
      return CF_ERRF("Screenshot already pending for display {}",
                     display_number);
    }

    auto& pending_screenshot = it->second;
    pending_screenshot.path = path;
    pending_screenshot.finished_promise =
        std::move(screenshot_finished_promise);
  }

  static constexpr const int kScreenshotTimeoutSeconds = 5;
  auto result = screenshot_finished_future.wait_for(
      std::chrono::seconds(kScreenshotTimeoutSeconds));
  CF_EXPECT(result == std::future_status::ready,
            "Failed to get screenshot from webrtc display handler within "
                << kScreenshotTimeoutSeconds << " seconds.");

  return screenshot_finished_future.get();
}

void ScreenshotHandler::OnFrame(std::uint32_t display_number,
                                std::uint32_t frame_width,
                                std::uint32_t frame_height,
                                std::uint32_t frame_fourcc_format,
                                std::uint32_t frame_stride_bytes,
                                std::uint8_t* frame_pixels) {
  std::string screenshot_path;
  std::unique_ptr<std::promise<Result<void>>> screenshot_finished_promise;

  {
    std::lock_guard<std::mutex> lock(pending_screenshot_displays_mutex_);

    auto pending_screenshot_it =
        pending_screenshot_displays_.find(display_number);
    if (pending_screenshot_it == pending_screenshot_displays_.end()) {
      return;
    }
    PendingScreenshot& pending_screenshot = pending_screenshot_it->second;

    screenshot_path = pending_screenshot.path;
    screenshot_finished_promise =
        std::move(pending_screenshot.finished_promise);

    pending_screenshot_displays_.erase(pending_screenshot_it);
  }

  uint8_t* encoded = nullptr;
  size_t size = WebPEncodeLosslessRGBA(frame_pixels, frame_width, frame_height,
                                       frame_stride_bytes, &encoded);
  if (size == 0) {
    LOG(ERROR) << "Failed to encode display screenshot for " << screenshot_path;
    screenshot_finished_promise->set_value(
        CF_ERR("Failed to encode display screenshot for " << screenshot_path));
    return;
  }

  std::string snapshot_content(reinterpret_cast<const char*>(encoded), size);
  const bool success =
      android::base::WriteStringToFile(snapshot_content, screenshot_path);
  WebPFree(encoded);
  if (!success) {
    LOG(ERROR) << "Failed to save display screenshot to " << screenshot_path;
    screenshot_finished_promise->set_value(
        CF_ERR("Failed to save display screenshot to " << screenshot_path));
    return;
  }

  LOG(INFO) << "Saved screenshot for display " << display_number << " to "
            << screenshot_path;
  screenshot_finished_promise->set_value({});
}

}  // namespace cuttlefish
