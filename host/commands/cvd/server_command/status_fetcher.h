/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include <sys/types.h>

#include <mutex>
#include <string>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/json.h"
#include "common/libs/utils/result.h"
#include "host/commands/cvd/instance_manager.h"
#include "host/commands/cvd/server_command/subprocess_waiter.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

struct StatusFetcherInput {
  const uid_t uid;
  const std::string subcmd;
  const cvd_common::Args cmd_args;
  const cvd_common::Envs envs;
  const cvd_common::Args selector_args;
  const std::string working_dir;
  SharedFD stdin_fd;
  const std::string android_host_out;
  const std::string home;
  const std::string bin;
  const std::string bin_path;
};

struct StatusFetcherOutput {
  std::string stderr_buf;
  Json::Value json_from_stdout;
  cvd::Response response;
};

class StatusFetcher {
 public:
  StatusFetcher(InstanceManager& instance_manager)
      : instance_manager_(instance_manager) {}
  Result<void> Interrupt();
  Result<StatusFetcherOutput> FetchOneInstanceStatus(const StatusFetcherInput&);

 private:
  static Result<SharedFD> RedirectStdoutFile();
  static Result<SharedFD> RedirectStderrFile();

  Result<CommandInvocationInfo> ExtractInfoPerInstance(
      const uid_t uid, const std::string& subcmd,
      const cvd_common::Args& cmd_args, const cvd_common::Envs& envs,
      const cvd_common::Args& selector_args,
      const std::string& android_host_out, const std::string& home,
      const std::string& bin, const std::string& bin_path) const;

  std::mutex interruptible_;
  bool interrupted_ = false;
  InstanceManager& instance_manager_;
  // needs to be exclusively owned by StatusFetcher
  SubprocessWaiter subprocess_waiter_;
};

}  // namespace cuttlefish
