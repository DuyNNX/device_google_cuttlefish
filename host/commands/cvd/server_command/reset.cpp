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

class CvdResetHandler : public CvdServerHandler {
  struct RunCvdInfo {
    pid_t pid;
    std::string bin_path;
    std::string home;
  };
  static inline const char kReset[] = "reset";

 public:
  INJECT(CvdResetHandler(InstanceManager& instance_manager, CvdServer& server))
      : instance_manager_(instance_manager), server_(server) {}

  Result<bool> CanHandle(const RequestWithStdio& request) const override {
    auto invocation = ParseInvocation(request.Message());
    return (invocation.command == kReset);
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

  cvd_common::Args CmdList() const override { return {kReset}; }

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
    auto subdirs = DirectoryContents("/proc");
    std::vector<RunCvdInfo> run_cvd_proc_infos;
    std::regex pid_dir_pattern("[0-9]+");
    for (const auto& subdir : subdirs) {
      if (std::regex_match(subdir, pid_dir_pattern)) {
        int pid;
        if (!android::base::ParseInt(subdir, &pid)) {
          continue;
        }
        auto bin_path_result = GetRunCvdBinPath(pid);
        if (!bin_path_result.ok()) {
          LOG(ERROR) << bin_path_result.error().Trace();
          continue;
        }

        auto login_uid_result = LoginUid(pid);
        if (!login_uid_result.ok()) {
          LOG(ERROR) << login_uid_result.error().Trace();
          continue;
        }
        if (client_uid != *login_uid_result) {
          continue;
        }

        auto home_result = GetHome(pid);
        if (!home_result.ok()) {
          LOG(ERROR) << home_result.error().Trace();
          continue;
        }
        run_cvd_proc_infos.emplace_back(RunCvdInfo{
            .bin_path = *bin_path_result, .pid = pid, .home = *home_result});
      }
    }
    return run_cvd_proc_infos;
  }

  // Returns the whole contents of /proc/pid/suffix in a std::string
  static Result<std::string> ReadAllContents(const pid_t pid,
                                             const std::string& suffix) {
    std::stringstream file_name_stream;
    file_name_stream << "/proc/" << pid << "/" << suffix;
    auto file = SharedFD::Open(file_name_stream.str(), O_RDONLY);
    CF_EXPECT(file->IsOpen());
    auto contents = CF_EXPECT(ReadAll(file));
    return contents;
  }

  // find the bin path, given that the pid directory is for a run_cvd process
  static Result<std::string> GetRunCvdBinPath(const pid_t pid) {
    auto exec_file_path = CF_EXPECT(ReadAllContents(pid, "cmdline"));
    std::string cmdline = cpp_basename(exec_file_path);
    CF_EXPECT(cmdline == "run_cvd");

    // /a/b/c/run_cvd --> bin_path: /a/b/c
    int size_of_run_cvd = std::string("run_cvd").size();
    std::string bin_path =
        exec_file_path.substr(0, exec_file_path.size() - 1 - size_of_run_cvd);
    return bin_path;
  }

  static Result<std::string> GetHome(const pid_t pid) {
    auto envs = CF_EXPECT(GetEnvs(pid));
    CF_EXPECT(Contains(envs, "HOME"));
    const auto home = envs.at("HOME");
    CF_EXPECT(!home.empty());
    return home;
  }

  static Result<cvd_common::Envs> GetEnvs(const pid_t pid) {
    std::string envs_string_delimited_by_null =
        CF_EXPECT(ReadAllContents(pid, "environ"));
    auto tokenized_envs = TokenizeByNullChar(envs_string_delimited_by_null);
    cvd_common::Envs envs;
    for (const auto& token : tokenized_envs) {
      auto pos = token.find_first_of('=');
      if (pos == std::string::npos) {
        LOG(ERROR) << "Found an invalid env: " << token << " and ignored.";
        continue;
      }
      std::string key = token.substr(0, pos);
      std::string value = token.substr(pos + 1);
      envs[key] = value;
    }
    return envs;
  }

  static Result<uid_t> LoginUid(const pid_t pid) {
    std::string login_uid_str = CF_EXPECT(ReadAllContents(pid, "loginuid"));
    int login_uid;
    CF_EXPECT(android::base::ParseInt(login_uid_str, &login_uid));
    return login_uid;
  }

  // Before calling this, make sure fd is open for read
  static Result<std::string> ReadAll(SharedFD fd) {
    std::string read_buf;
    constexpr const size_t read_size = 512;
    char buf[read_size + 1] = {0};
    ssize_t nread;
    while ((nread = ReadExact(fd, buf, read_size)) == read_size) {
      // we need to append '\0' as well
      for (ssize_t i = 0; i < nread; i++) {
        read_buf.append(1, buf[i]);
      }
      memset(buf, 0, read_size);
    }
    CF_EXPECT(nread >= 0, "Read error: the returned nread was: "
                              << nread << " and the errno was "
                              << fd->GetErrno() << "So far, the read_buf is "
                              << read_buf);
    return read_buf;
  }

  static std::vector<std::string> TokenizeByNullChar(const std::string& s) {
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
CvdResetComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, CvdResetHandler>();
}

}  // namespace cuttlefish
