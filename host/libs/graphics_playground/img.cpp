/*
 * Copyright (C) 2021 The Android Open Source Project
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

#include "host/libs/graphics_playground/img.h"

#include <cctype>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <ostream>
#include <sstream>
#include <string>

#include <android-base/logging.h>
#include <android-base/strings.h>

void SaveRGBAToBitmapFile(uint32_t w, uint32_t h, uint8_t* rgba_pixels, const std::string& filename) {
  std::ofstream bitmap(filename, std::ofstream::out | std::ofstream::binary);
  if (!bitmap.is_open()) {
    LOG(ERROR) << "Failed to open " << filename;
    return;
  }

  static constexpr const uint32_t kBytesPerPixel = 4;
  uint32_t bitmap_pixels_size = w * h * kBytesPerPixel;
  uint32_t bitmap_header_size = 14;
  uint32_t bitmap_dib_header_size = 108;
  uint32_t bitmap_headers_size = bitmap_header_size + bitmap_dib_header_size;
  uint32_t bitmap_file_size = bitmap_headers_size + bitmap_pixels_size;

  auto WriteAsBytes = [&](const auto& value) {
    bitmap.write(reinterpret_cast<const char*>(&value), sizeof(value));
  };
  auto WriteCharAsBytes = [&](const char value) {
    WriteAsBytes(value);
  };
  auto WriteUint16AsBytes = [&](const uint16_t value) {
    WriteAsBytes(value);
  };
  auto WriteUint32AsBytes = [&](const uint32_t value) {
    WriteAsBytes(value);
  };

  WriteCharAsBytes(0x42); // "B"
  WriteCharAsBytes(0x4D); // "M"
  WriteUint32AsBytes(bitmap_file_size);
  WriteCharAsBytes(0); // reserved 1
  WriteCharAsBytes(0); // reserved 1
  WriteCharAsBytes(0); // reserved 2
  WriteCharAsBytes(0); // reserved 2
  WriteUint32AsBytes(bitmap_headers_size); // offset to actual pixel data
  WriteUint32AsBytes(bitmap_dib_header_size);
  WriteUint32AsBytes(w);
  WriteUint32AsBytes(h);
  WriteUint16AsBytes(1); // number of planes
  WriteUint16AsBytes(32); // bits per pixel
  WriteUint32AsBytes(0x03); // compression/format
  WriteUint32AsBytes(bitmap_pixels_size); // image size
  WriteUint32AsBytes(0); // horizontal print reset
  WriteUint32AsBytes(0); // vertical print reset
  WriteUint32AsBytes(0); // num_palette_colors
  WriteUint32AsBytes(0); // num_important_colors
  WriteUint32AsBytes(0x000000FF); // red channel mask
  WriteUint32AsBytes(0x0000FF00); // green channel mask
  WriteUint32AsBytes(0x00FF0000); // blue channel mask
  WriteUint32AsBytes(0xFF000000); // alpha channel mask
  WriteUint32AsBytes(0x206e6957); // "win"
  for (uint32_t i = 0; i < 36; i++) { WriteCharAsBytes(0); } // cie color space
  WriteUint32AsBytes(0); // "win"
  WriteUint32AsBytes(0); // "win"
  WriteUint32AsBytes(0); // "win"

  uint32_t stride_bytes = w * 4;
  for (uint32_t current_y = 0; current_y < h; current_y++) {
    uint32_t flipped_y = h - current_y - 1;

    uint8_t* current_pixel = rgba_pixels + (stride_bytes * flipped_y);
    for (uint32_t current_x = 0; current_x < w; current_x++) {
      WriteAsBytes(*current_pixel);
      ++current_pixel;
      WriteAsBytes(*current_pixel);
      ++current_pixel;
      WriteAsBytes(*current_pixel);
      ++current_pixel;
      WriteAsBytes(*current_pixel);
      ++current_pixel;
    }
  }

  bitmap.close();
  LOG(INFO) << "Saved bitmap to " << filename;
}
