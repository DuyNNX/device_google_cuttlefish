//
// Copyright (C) 2020 The Android Open Source Project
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

#include "common/libs/utils/tee.h"

#include <sys/types.h>
#include <sys/stat.h>
#include <fcntl.h>

#include <android-base/logging.h>

#include "common/libs/utils/subprocess.h"

namespace {

#ifdef CUTTLEFISH_HOST
std::string kTeeLocation = "/usr/bin/tee";
#elif defined(ANDROID)
std::string kTeeLocation = "/bin/tee";
#endif

} // namespace

namespace cvd {

// the host glibc is too old
#ifndef O_TMPFILE
#define O_TMPFILE 020000000 | O_DIRECTORY
#endif

TeeStderrToFile::TeeStderrToFile(const std::string& dir_path) {
  LOG(INFO) << dir_path;
  original_stderr_ = SharedFD::Dup(2);
  output_fd_ = SharedFD::Open(dir_path.c_str(), O_RDWR | O_TMPFILE, 0644);
  if (!output_fd_->IsOpen()) {
    LOG(ERROR) << "Could not open " << dir_path << ": " << output_fd_->StrError();
  }

  SharedFD::Pipe(&stderr_read_, &stderr_write_);
  stderr_write_->UNMANAGED_Dup2(2);
}

Command TeeStderrToFile::Command() {
  class Command tee(kTeeLocation);
  tee.RedirectStdIO(cvd::Subprocess::StdIOChannel::kStdIn, stderr_read_);
  tee.RedirectStdIO(cvd::Subprocess::StdIOChannel::kStdOut, output_fd_);
  tee.RedirectStdIO(cvd::Subprocess::StdIOChannel::kStdErr, output_fd_);
  tee.AddParameter("--append");
  tee.AddParameter("--output-error=warn");
  tee.AddParameter("/dev/fd/", original_stderr_);

  return tee;
}

void TeeStderrToFile::LinkFile(const std::string& file_path) {
  if (output_fd_->LinkAtAbsolute(file_path)) {
    LOG(ERROR) << "Could not link stderr to " << file_path << ": "
               << output_fd_->StrError();
  }
}

} // namespace cvd
