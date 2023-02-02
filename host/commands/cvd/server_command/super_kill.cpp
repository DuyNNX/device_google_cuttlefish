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
#include <signal.h>
#include <sys/types.h>

#include <cstring>
#include <iostream>
#include <mutex>
#include <regex>
#include <sstream>
#include <string>
#include <vector>

#include <android-base/file.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/files.h"
#include "host/commands/cvd/server_command/components.h"
#include "host/commands/cvd/server_command/utils.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

class CvdSuperKillHandler : public CvdServerHandler {
  struct RunCvdInfo {
    pid_t pid;
    std::string bin_path;
    std::string home;
  };

 public:
  INJECT(CvdSuperKillHandler(InstanceManager& instance_manager,
                             CvdServer& server))
      : instance_manager_(instance_manager), server_(server) {}

  Result<bool> CanHandle(const RequestWithStdio& request) const override {
    auto invocation = ParseInvocation(request.Message());
    return (invocation.command == "super-kill");
  }

  Result<cvd::Response> Handle(const RequestWithStdio& request) override {
    std::unique_lock interrupt_lock(interruptible_);
    if (interrupted_) {
      return CF_ERR("Interrupted");
    }
    CF_EXPECT(request.Credentials() != std::nullopt);
    const uid_t client_uid = request.Credentials()->uid;

    cvd::Response response;
    response.mutable_command_response();  // Sets oneof member
    response.mutable_status()->set_code(cvd::Status::OK);

    CF_EXPECT(CanHandle(request));

    instance_manager_.CvdClear(request.Out(), request.Err());

    std::stringstream ss;
    auto run_cvd_procs = CF_EXPECT(FindRunCvdProcesses(client_uid));
    for (const auto& run_cvd_proc : run_cvd_procs) {
      TryStopCvd(run_cvd_proc.home, run_cvd_proc.bin_path);
      kill(run_cvd_proc.pid, SIGKILL);
    }

    server_.Stop();
    return response;
  }

  Result<void> Interrupt() override { return CF_ERR("Can't interrupt"); }

  cvd_common::Args CmdList() const override { return {"super-kill"}; }

 private:
  void TryStopCvd(const std::string& home, const std::string& bin_path) {
    std::string cvd_stop_bin_path = bin_path + "/cvd_internal_stop";
    if (!FileExists(cvd_stop_bin_path)) {
      cvd_stop_bin_path = bin_path + "/stop_cvd";
    }
    LOG(ERROR) << "Trying HOME=" << home
               << " ANDROID_HOST_OUT=" << android::base::Dirname(bin_path)
               << " " << cvd_stop_bin_path;
    Command cmd(cvd_stop_bin_path);
    cmd.AddEnvironmentVariable("HOME", home);
    cmd.AddEnvironmentVariable("ANDROID_HOST_OUT",
                               android::base::Dirname(bin_path));
    RunWithManagedStdio(std::move(cmd), nullptr, nullptr, nullptr);
  }

  Result<std::vector<RunCvdInfo>> FindRunCvdProcesses(const uid_t client_uid) {
    CF_EXPECT(DirectoryExists("/proc"));
    auto dirs = DirectoryContents("/proc");
    std::vector<RunCvdInfo> run_cvd_proc_infos;
    std::regex pid_dir_pattern("[0-9]+");
    for (const auto& dir : dirs) {
      if (std::regex_match(dir, pid_dir_pattern)) {
        int pid;
        if (!android::base::ParseInt(dir, &pid)) {
          continue;
        }
        std::stringstream cmdline_file_stream;
        cmdline_file_stream << "/proc/" << pid << "/cmdline";
        auto cmdline_file = SharedFD::Open(cmdline_file_stream.str(), O_RDONLY);
        if (!cmdline_file->IsOpen()) {
          continue;
        }

        std::string full_cmdline = ReadAll(cmdline_file);
        std::string cmdline = cpp_basename(full_cmdline);
        if (cmdline != "run_cvd") {
          continue;
        }
        // /a/b/c/run_cvd --> /a/b/c, "run_cvd"
        int size_of_run_cvd = std::string("run_cvd").size();
        std::string bin_path =
            full_cmdline.substr(0, full_cmdline.size() - 1 - size_of_run_cvd);

        std::stringstream loginuid_file_stream;
        loginuid_file_stream << "/proc/" << pid << "/loginuid";
        auto loginuid_file =
            SharedFD::Open(loginuid_file_stream.str(), O_RDONLY);
        if (!loginuid_file->IsOpen()) {
          continue;
        }
        std::string loginuid_str = ReadAll(loginuid_file);
        int login_uid;
        CF_EXPECT(android::base::ParseInt(loginuid_str, &login_uid));
        if (client_uid != login_uid) {
          continue;
        }

        std::stringstream env_file_stream;
        env_file_stream << "/proc/" << pid << "/environ";
        auto env_file = SharedFD::Open(env_file_stream.str(), O_RDONLY);
        auto zero_delimited_envs = ReadAll(env_file);
        std::vector<std::string> tokenized_envs =
            ZeroTokenize(zero_delimited_envs);
        std::string home_dir;
        for (const auto& token : tokenized_envs) {
          if (!android::base::StartsWith(token, "HOME=")) {
            continue;
          }
          auto pos = token.find_first_of('=');
          home_dir = token.substr(pos + 1);
          break;
        }
        CF_EXPECT(!home_dir.empty());

        run_cvd_proc_infos.emplace_back(
            RunCvdInfo{.bin_path = bin_path, .pid = pid, .home = home_dir});
      }
    }
    return run_cvd_proc_infos;
  }

  std::string ReadAll(SharedFD fd) {
    std::string read_buf;
    constexpr const size_t read_size = 10;
    char buf[read_size + 1] = {0};
    ssize_t nread;
    while ((nread = fd->Read(buf, read_size)) > 0) {
      //      read_buf.append(buf);
      for (ssize_t i = 0; i < nread; i++) {
        read_buf.append(1, buf[i]);
      }
      memset(buf, 0, read_size);
    }
    return read_buf;
  }

  std::vector<std::string> ZeroTokenize(const std::string& s) {
    if (s.empty()) {
      return {};
    }
    std::vector<std::string> tokens;
    std::string token;
    for (int i = 0; i < s.size(); i++) {
      if (s.at(i) != 0) {
        token.append(1, s.at(i));
      } else {
        tokens.emplace_back(token);
        token.clear();
      }
    }
    if (!token.empty()) {
      tokens.emplace_back(token);
    }
    return tokens;
  }

  std::vector<pid_t> run_cvd_pids;
  std::mutex interruptible_;
  bool interrupted_ = false;
  InstanceManager& instance_manager_;
  CvdServer& server_;
};

fruit::Component<fruit::Required<InstanceManager, CvdServer>>
CvdSuperKillComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, CvdSuperKillHandler>();
}

}  // namespace cuttlefish
