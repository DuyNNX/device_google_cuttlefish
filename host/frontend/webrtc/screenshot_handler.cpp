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

#include <SkBitmap.h>
#include <SkCodec.h>
#include <SkData.h>
#include <SkImage.h>
#include <SkJpegDecoder.h>
#include <SkJpegEncoder.h>
#include <SkPngEncoder.h>
#include <SkRefCnt.h>
#include <SkStream.h>
#include <SkWebpDecoder.h>
#include <SkWebpEncoder.h>

namespace cuttlefish {
namespace {

// NOTE: Skia does not currently have a way to go from YUV to RGBA currently.
// This does an extra pass through encode and decode for simplicity below.
Result<sk_sp<SkImage>> GetSkImage(
    const webrtc_streaming::VideoFrameBuffer& frame) {
  const SkImageInfo y_plane_info =
      SkImageInfo::Make(frame.WidthY(), frame.HeightY(), kAlpha_8_SkColorType,
                        kUnknown_SkAlphaType);
  const SkImageInfo u_plane_info =
      SkImageInfo::Make(frame.WidthU(), frame.HeightU(), kAlpha_8_SkColorType,
                        kUnknown_SkAlphaType);
  const SkImageInfo v_plane_info =
      SkImageInfo::Make(frame.WidthV(), frame.HeightV(), kAlpha_8_SkColorType,
                        kUnknown_SkAlphaType);

  SkPixmap y_pixmap(y_plane_info, frame.DataY(), frame.StrideY());
  SkPixmap u_pixmap(u_plane_info, frame.DataU(), frame.StrideU());
  SkPixmap v_pixmap(v_plane_info, frame.DataV(), frame.StrideV());

  const SkISize yuv_dimensions{frame.width(), frame.height()};
  const SkYUVAInfo yuv_info(yuv_dimensions, SkYUVAInfo::PlaneConfig::kY_U_V,
                            SkYUVAInfo::Subsampling::k420,
                            kJPEG_Full_SkYUVColorSpace);
  const SkPixmap yuv_plane_pixmaps[SkYUVAInfo::kMaxPlanes] = {
      y_pixmap,
      u_pixmap,
      v_pixmap,
  };
  const SkYUVAPixmaps yuv_pixmaps =
      SkYUVAPixmaps::FromExternalPixmaps(yuv_info, yuv_plane_pixmaps);

  SkDynamicMemoryWStream stream;
  CF_EXPECT(SkJpegEncoder::Encode(&stream, yuv_pixmaps, nullptr, {}),
            "Failed to encode to JPG for conversion.");

  SkCodec::Result codec_result;
  auto codec = SkJpegDecoder::Decode(stream.detachAsData(), &codec_result);
  CF_EXPECT_EQ(codec_result, SkCodec::kSuccess,
               "Failed to decode from JPG for conversion.");
  CF_EXPECT(codec != nullptr,
            "Failed to get decoder codec from JPG conversion.");

  auto [image, result] = codec->getImage();
  CF_EXPECT_EQ(result, SkCodec::Result::kSuccess,
               "Failed to get skia image from codec.");

  return image;
}

}  // namespace

Result<void> ScreenshotHandler::Screenshot(std::uint32_t display_number,
                                           const std::string& screenshot_path) {
  SharedFrameFuture frame_future;
  {
    std::lock_guard<std::mutex> lock(pending_screenshot_displays_mutex_);

    auto [it, inserted] = pending_screenshot_displays_.emplace(
        display_number, SharedFramePromise{});
    if (!inserted) {
      return CF_ERRF("Screenshot already pending for display {}",
                     display_number);
    }

    frame_future = it->second.get_future().share();
  }

  static constexpr const int kScreenshotTimeoutSeconds = 5;
  auto result =
      frame_future.wait_for(std::chrono::seconds(kScreenshotTimeoutSeconds));
  CF_EXPECT(result == std::future_status::ready,
            "Failed to get screenshot from webrtc display handler within "
                << kScreenshotTimeoutSeconds << " seconds.");

  SharedFrame frame = frame_future.get();

  sk_sp<SkImage> screenshot_image =
      CF_EXPECT(GetSkImage(*frame), "Failed to get skia image from raw frame.");

  sk_sp<SkData> screenshot_data;
  if (screenshot_path.ends_with(".jpg")) {
    screenshot_data =
        SkJpegEncoder::Encode(nullptr, screenshot_image.get(), {});
    CF_EXPECT(screenshot_data != nullptr, "Failed to encode to JPEG.");
  } else if (screenshot_path.ends_with(".png")) {
    screenshot_data = SkPngEncoder::Encode(nullptr, screenshot_image.get(), {});
    CF_EXPECT(screenshot_data != nullptr, "Failed to encode to PNG.");
  } else if (screenshot_path.ends_with(".webp")) {
    screenshot_data =
        SkWebpEncoder::Encode(nullptr, screenshot_image.get(), {});
    CF_EXPECT(screenshot_data != nullptr, "Failed to encode to WEBP.");
  } else {
    return CF_ERR("Unsupport file format: " << screenshot_path);
  }

  SkFILEWStream screenshot_file(screenshot_path.c_str());
  CF_EXPECT(screenshot_file.isValid(),
            "Failed to open " << screenshot_path << " for writing.");

  CF_EXPECT(
      screenshot_file.write(screenshot_data->data(), screenshot_data->size()),
      "Failed to fully write png content to " << screenshot_path << ".");

  return {};
}

void ScreenshotHandler::OnFrame(std::uint32_t display_number,
                                SharedFrame& frame) {
  std::lock_guard<std::mutex> lock(pending_screenshot_displays_mutex_);

  auto pending_screenshot_it =
      pending_screenshot_displays_.find(display_number);
  if (pending_screenshot_it == pending_screenshot_displays_.end()) {
    return;
  }
  SharedFramePromise& frame_promise = pending_screenshot_it->second;

  frame_promise.set_value(frame);

  pending_screenshot_displays_.erase(pending_screenshot_it);
}

}  // namespace cuttlefish
