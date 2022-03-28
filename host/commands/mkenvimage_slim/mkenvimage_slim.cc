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

#include <zlib.h>

#include <android-base/strings.h>
#include <android-base/logging.h>
#include <gflags/gflags.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/result.h"

#define PAD_VALUE (0xff)
#define CRC_SIZE (sizeof(uint32_t))

DEFINE_uint32(env_size, 4096, "file size of resulting env");
DEFINE_string(output_path, "", "output file path");
DEFINE_string(input_path, "", "input file path");
namespace cuttlefish {
namespace {
std::string USAGE_MESSAGE =
    "<flags>\n"
    "\n"
    "env_size - length in bytes of the resulting env image. Defaults to 4kb.\n"
    "input_path - path to input key value mapping as a text file\n"
    "output_path - path to write resulting environment image including CRC to\n";
} // namespace

Result<int> MkenvimageSlimMain(int argc, char** argv) {
    int ret = 0;
    ::android::base::InitLogging(argv, android::base::StderrLogger);
    gflags::SetUsageMessage(USAGE_MESSAGE);
    gflags::ParseCommandLineFlags(&argc, &argv, true);
    CHECK(FileExists(FLAGS_input_path)) << "Input env must exist.";
    CHECK(FLAGS_output_path != "") << "Output env path isn't defined.";
    CHECK(FLAGS_env_size != 0) << "env size can't be 0.";
    CHECK(!(FLAGS_env_size % 512)) << "env size must be multiple of 512.";
    CHECK(FileSize(FLAGS_input_path) <= (FLAGS_env_size - CRC_SIZE)) << "Input env must fit within env_size specified.";

    uint8_t *env_buffer = (uint8_t*)malloc (sizeof(uint8_t) * FLAGS_env_size);
    CHECK(env_buffer) << "malloc for env buffer failed";

    uint8_t *env_ptr = env_buffer + CRC_SIZE;
    memset(env_ptr, PAD_VALUE, FLAGS_env_size - CRC_SIZE);
    memcpy(env_ptr, ReadFile(FLAGS_input_path).c_str(), FileSize(FLAGS_input_path));
    env_ptr[FileSize(FLAGS_input_path)] = 0; // final byte after the env must be NULL
    uint32_t crc = crc32(0, env_ptr, FLAGS_env_size - CRC_SIZE);
    memcpy(env_buffer, &crc, sizeof(uint32_t));

    auto output_fd = SharedFD::Creat(FLAGS_output_path, S_IRUSR | S_IWUSR | S_IRGRP | S_IWGRP);
    if (!output_fd->IsOpen()) {
        ret = errno;
        LOG(ERROR) << "Couldn't open the output file " << FLAGS_output_path;
    } else if (FLAGS_env_size != WriteAll(output_fd, (char*)env_buffer, FLAGS_env_size)) {
        ret = errno;
        LOG(ERROR) << "Couldn't complete write to " << FLAGS_output_path;
        RemoveFile(FLAGS_output_path);
    }

    free(env_buffer);
    return ret;
}
} // namespace cuttlefish

int main(int argc, char** argv) {
  auto res = cuttlefish::MkenvimageSlimMain(argc, argv);
  CHECK(res.ok()) << "mkenvimage_slim failed: \n" << res.error();
  return *res;
}
