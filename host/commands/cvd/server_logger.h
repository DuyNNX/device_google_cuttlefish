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

#pragma once

#include <functional>
#include <optional>
#include <string>
#include <vector>

#include <android-base/file.h>
#include <android-base/logging.h>

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

class ServerFileLogger {
 public:
  /*
   * the log file would be:
   *  /tmp/.cuttlefish_server/server.log
   *
   * This can be overridden with log_file_name
   */
  static std::optional<ServerFileLogger> GenerateServerFileLogger(
      const std::optional<std::string>& log_file_path = std::nullopt);
  void InitLogging();

 private:
  ServerFileLogger(const std::string& log_file_path);
  bool Init();
  std::function<void(android::base::LogId, android::base::LogSeverity,
                     const char*, const char*, unsigned int, const char*)>
  GetLogger();
  void ServerLogServerFileLogger(android::base::LogId,
                                 android::base::LogSeverity severity,
                                 const char* tag, const char* file,
                                 unsigned int line, const char* message);
  std::string log_file_path_;
  std::string prog_path_;
  std::vector<char*> argv_;
  SharedFD log_file_fd_;
};

}  // namespace cuttlefish
