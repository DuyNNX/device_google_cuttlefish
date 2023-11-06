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

#include "host/commands/cvd/server_command/status_fetcher.h"

#include <mutex>
#include <vector>

#include "common/libs/fs/shared_buf.h"
#include "host/commands/cvd/server_command/utils.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace {

struct CommandInvocationInfo {
  std::string command;
  std::string bin;
  std::string bin_path;
  std::string home;
  std::string host_artifacts_path;
  uid_t uid;
  std::vector<std::string> args;
  cvd_common::Envs envs;
};

class StatusFetcherImpl : public StatusFetcher {
 public:
  INJECT(StatusFetcherImpl(InstanceManager& instance_manager,
                           SubprocessWaiter& subprocess_waiter))
      : instance_manager_(instance_manager),
        subprocess_waiter_(subprocess_waiter) {}

  Result<void> Interrupt() override {
    std::lock_guard interrupt_lock(interruptible_);
    interrupted_ = true;
    CF_EXPECT(subprocess_waiter_.Interrupt());
    return {};
  }
  Result<StatusFetcherOutput> FetchOneInstanceStatus(
      const StatusFetcherInput&) override;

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
  SubprocessWaiter& subprocess_waiter_;
};

Result<SharedFD> CreateFileToRedirect(const std::string& stderr_or_stdout) {
  std::stringstream mem_fd_name;
  CF_EXPECT(!stderr_or_stdout.empty());
  mem_fd_name << "cvd.status." << stderr_or_stdout << "."
              << std::this_thread::get_id();
  SharedFD fd = SharedFD::MemfdCreate(mem_fd_name.str());
  CF_EXPECT(fd->IsOpen());
  return fd;
}

Result<SharedFD> StatusFetcherImpl::RedirectStdoutFile() {
  return CreateFileToRedirect("stdout");
}

Result<SharedFD> StatusFetcherImpl::RedirectStderrFile() {
  return CreateFileToRedirect("stderr");
}

// must be always per instance
Result<CommandInvocationInfo> StatusFetcherImpl::ExtractInfoPerInstance(
    const uid_t uid, const std::string& subcmd,
    const cvd_common::Args& cmd_args, const cvd_common::Envs& envs,
    const cvd_common::Args& selector_args, const std::string& android_host_out,
    const std::string& home, const std::string& bin,
    const std::string& bin_path) const {
  CF_EXPECT(Contains(envs, kCuttlefishInstanceEnvVarName));
  CommandInvocationInfo result = {.command = subcmd,
                                  .bin = bin,
                                  .bin_path = bin_path,
                                  .home = home,
                                  .host_artifacts_path = android_host_out,
                                  .uid = uid,
                                  .args = cmd_args,
                                  .envs = envs};
  result.envs["HOME"] = home;
  auto instance_record =
      CF_EXPECT(instance_manager_.SelectInstance(selector_args, envs, uid));
  return result;
}

Result<StatusFetcherOutput> StatusFetcherImpl::FetchOneInstanceStatus(
    const StatusFetcherInput& param) {
  std::unique_lock interrupt_lock(interruptible_);
  CF_EXPECT(!interrupted_, "Interrupted");
  auto invocation_info = CF_EXPECT(ExtractInfoPerInstance(
      param.uid, param.subcmd, param.cmd_args, param.envs, param.selector_args,
      param.android_host_out, param.home, param.bin, param.bin_path));
  SharedFD redirect_stdout_fd = CF_EXPECT(RedirectStdoutFile());
  SharedFD redirect_stderr_fd = CF_EXPECT(RedirectStderrFile());
  ConstructCommandParam construct_cmd_param{
      .bin_path = invocation_info.bin_path,
      .home = invocation_info.home,
      .args = invocation_info.args,
      .envs = invocation_info.envs,
      .working_dir = param.working_dir,
      .command_name = invocation_info.bin,
      .in = param.stdin_fd,
      .out = redirect_stdout_fd,
      .err = redirect_stderr_fd};
  Command command = CF_EXPECT(ConstructCommand(construct_cmd_param));

  SubprocessOptions options;
  CF_EXPECT(subprocess_waiter_.Setup(command.Start(options)));

  interrupt_lock.unlock();
  auto infop = CF_EXPECT(subprocess_waiter_.Wait());

  CF_EXPECT_EQ(redirect_stdout_fd->LSeek(0, SEEK_SET), 0);
  CF_EXPECT_EQ(redirect_stderr_fd->LSeek(0, SEEK_SET), 0);

  std::string serialized_json;
  CF_EXPECT_GE(ReadAll(redirect_stdout_fd, &serialized_json), 0);

  // old branches will print nothing
  if (serialized_json.empty()) {
    serialized_json = "[{\"warning\" : \"cvd-status-unsupported device\"}]";
  }

  std::string status_stderr;
  CF_EXPECT_GE(ReadAll(redirect_stderr_fd, &status_stderr), 0);

  auto deserialized_json = CF_EXPECT(ParseJson(serialized_json));
  return StatusFetcherOutput{
      .stderr_buf = status_stderr,
      .json_from_stdout = deserialized_json,
      .response = ResponseFromSiginfo(infop),
  };
}

}  // namespace

fruit::Component<fruit::Required<InstanceManager, SubprocessWaiter>,
                 StatusFetcher>
CvdStatusFetcherCommandComponent() {
  return fruit::createComponent().bind<StatusFetcher, StatusFetcherImpl>();
}

StatusFetcher::~StatusFetcher() {}

}  // namespace cuttlefish
