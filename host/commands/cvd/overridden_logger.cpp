//
// Copyright (C) 2023 The Android Open Source Project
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

#include "host/commands/cvd/overridden_logger.h"

#include <string>

#include <android-base/logging.h>
#include <android-base/threads.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/utils/tee_logging.h"

namespace cuttlefish {

static void SetLoggerWithCarryoverStderr(const SharedFD& carryover_stderr_fd) {
  auto log_callback = [carryover_stderr_fd](
                          android::base::LogId /* log_buffer_id */,
                          android::base::LogSeverity severity, const char* tag,
                          const char* file, unsigned int line,
                          const char* message) {
    SharedFD target(carryover_stderr_fd);
    time_t t = time(nullptr);
    struct tm now;
    localtime_r(&t, &now);
    auto output_string =
        StderrOutputGenerator(now, getpid(), android::base::GetThreadId(),
                              severity, tag, file, line, message);
    WriteAll(target, output_string);
  };
  android::base::SetLogger(log_callback);
}

OverriddenProcessLogger::OverriddenProcessLogger(const SharedFD& new_fd)
    : new_fd_(new_fd) {
  SetLoggerWithCarryoverStderr(new_fd_);
}

std::unique_ptr<OverriddenProcessLogger> OverriddenProcessLogger::GetLogger(
    const SharedFD& new_fd) {
  OverriddenProcessLogger* new_logger = new OverriddenProcessLogger(new_fd);
  return std::unique_ptr<OverriddenProcessLogger>(new_logger);
}

OverriddenProcessLogger::~OverriddenProcessLogger() {
  SetLoggerWithCarryoverStderr(SharedFD::Dup(2));
}

}  // namespace cuttlefish
