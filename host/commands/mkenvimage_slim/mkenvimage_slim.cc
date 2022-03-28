//
// Copyright (C) 2019 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

// Code here has been inspired by https://github.com/u-boot/u-boot/blob/master/tools/mkenvimage.c
// The bare minimum amount of functionality for our application is replicated.

#include <iostream>

#include <android-base/strings.h>
#include <android-base/logging.h>
#include <gflags/gflags.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/result.h"
#include "common/libs/utils/tee_logging.h"

#define PAD_VALUE (0xff)

DEFINE_uint32(env_size, 4096, "file size of resulting env");
DEFINE_string(output_path, "", "output file path");
DEFINE_string(input_path, "", "input file path");
namespace cuttlefish {
namespace {
std::string USAGE_MESSAGE =
    "<flags>\n"
    "\n"
    "env_size - lenght in bytes of the resulting env image. Defaults to 4kb.\n"
    "input_path - path to input key value mapping as a text file\n"
    "output_path - path to write resulting environment image including CRC to\n";

} // namespace

Result<int> MkenvimageSlimMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  gflags::SetUsageMessage(USAGE_MESSAGE);
  gflags::ParseCommandLineFlags(&argc, &argv, true);
  CHECK(FLAGS_input_path != "") << "Input env isn't defined.";
  CHECK(FLAGS_output_path != "") << "Output env isn't defined.";
  CHECK(FLAGS_env_size != 0) << "env size can't be 0.";
  CHECK(!(FLAGS_env_size % 512)) << "env size must be multiple of 512.";

  uint8_t *env_buffer = (uint8_t*)malloc (sizeof(uint8_t) * FLAGS_env_size);
  CHECK(env_buffer) << "malloc for env buffer failed";
  // CHECK IF file read in will fit within available space
  // memset the ram buffer to the pad value
  // READ in file to crc size + data buffer
  // compute CRC of everything starting at CRC_SIZE
  // write CRC to idx 0 in ram buffer
  // delete output file
  // create output file and write ram buffer to it
  // free ram buffer
  return 0;
}
} // namespace cuttlefish

int main(int argc, char** argv) {
  auto res = cuttlefish::MkenvimageSlimMain(argc, argv);
  CHECK(res.ok()) << "mkenvimage_slim failed: \n" << res.error();
  return *res;
}
