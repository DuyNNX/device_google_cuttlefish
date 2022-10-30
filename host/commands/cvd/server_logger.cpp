/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include "host/commands/cvd/server_logger.h"

#include <unistd.h>

#include <cstdio>
#include <cstdlib>

#include <android-base/threads.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/tee_logging.h"

namespace cuttlefish {

std::optional<ServerFileLogger> ServerFileLogger::GenerateServerFileLogger(
    const std::optional<std::string>& log_file_path) {
  ServerFileLogger logger(
      log_file_path.value_or("/tmp/.cuttlefish_server/.cuttlefish_server.log"));
  if (!logger.Init()) {
    return std::nullopt;
  }
  return logger;
}

ServerFileLogger::ServerFileLogger(const std::string& log_file_path)
    : log_file_path_(log_file_path), argv_{nullptr, nullptr} {
  // try realpath /proc/self/exe for the name of program
  std::string prog_path;
  if (android::base::Realpath("/proc/self/exe", &prog_path)) {
    prog_path_ = std::move(prog_path);
    return;
  }
  prog_path_ = android::base::GetExecutableDirectory() + "/cvd";
  argv_[0] = prog_path_.data();
  argv_[1] = nullptr;
}

void ServerFileLogger::InitLogging() {
  // daemon() is not yet called
  LOG(INFO) << "Cvd server log will be recorded in " << log_file_path_;
  android::base::InitLogging(argv_.data(), GetLogger());
  LOG(INFO) << "Cvd server logging started";
}

bool ServerFileLogger::Init() {
  // daemon() is not yet called
  auto dir_name = android::base::Dirname(log_file_path_);
  if (!EnsureDirectoryExists(dir_name).ok()) {
    LOG(ERROR) << "Cvd server log directory " << dir_name << " does not exist.";
  }
  log_file_fd_ = SharedFD::Open(log_file_path_.c_str(),
                                O_CREAT | O_APPEND | O_WRONLY, 0666);
  if (!log_file_fd_->IsOpen()) {
    LOG(ERROR) << "The cvd log file " << log_file_path_ << " cannot be opened.";
    return false;
  }
  return true;
}

std::function<void(android::base::LogId, android::base::LogSeverity,
                   const char*, const char*, unsigned int, const char*)>
ServerFileLogger::GetLogger() {
  return [this](android::base::LogId log_id,
                android::base::LogSeverity severity, const char* tag,
                const char* file, unsigned int line, const char* message) {
    return ServerLogServerFileLogger(log_id, severity, tag, file, line,
                                     message);
  };
}

void ServerFileLogger::ServerLogServerFileLogger(
    android::base::LogId, android::base::LogSeverity severity, const char* tag,
    const char* file, unsigned int line, const char* message) {
  // daemon() and android::base::InitLogging() were already called at this point
  struct tm now;
  time_t t = time(nullptr);
  localtime_r(&t, &now);
  auto output_string =
      StderrOutputGenerator(now, getpid(), android::base::GetThreadId(),
                            severity, tag, file, line, message);

  const auto log_file = log_file_path_.c_str();
  if (!log_file_fd_->IsOpen()) {
    // try to open again
    log_file_fd_ =
        SharedFD::Open(log_file, O_CREAT | O_APPEND | O_WRONLY, 0666);
    // if yet not open, gives up
    if (!log_file_fd_->IsOpen()) {
      fputs(output_string.c_str(), stderr);
      return;
    }
  }
  if (WriteAll(log_file_fd_, output_string) < 0) {
    fputs("Write to log file failed", stderr);
  }
}

}  // namespace cuttlefish
