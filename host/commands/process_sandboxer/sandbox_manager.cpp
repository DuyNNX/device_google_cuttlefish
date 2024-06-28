/*
 * Copyright (C) 2024 The Android Open Source Project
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
#include "host/commands/process_sandboxer/sandbox_manager.h"

#include <poll.h>
#include <signal.h>
#include <sys/signalfd.h>
#include <unistd.h>

#include <memory>
#include <sstream>

#include <absl/log/log.h>
#include <absl/log/vlog_is_on.h>
#include <absl/status/status.h>
#include <absl/status/statusor.h>
#include <absl/strings/str_format.h>
#include "sandboxed_api/util/path.h"

#include "host/commands/process_sandboxer/policies.h"

using absl::ErrnoToStatusCode;
using absl::OkStatus;
using absl::Status;
using absl::StatusCode;
using absl::StatusOr;
using sandbox2::Executor;
using sandbox2::Sandbox2;
using sapi::file::CleanPath;

namespace cuttlefish {
namespace process_sandboxer {

StatusOr<std::unique_ptr<SandboxManager>> SandboxManager::Create(
    HostInfo host_info) {
  std::unique_ptr<SandboxManager> manager(new SandboxManager());
  manager->host_info_ = std::move(host_info);
  manager->runtime_dir_ =
      absl::StrFormat("/tmp/sandbox_manager.%u.XXXXXX", getpid());
  if (mkdtemp(manager->runtime_dir_.data()) == nullptr) {
    return Status(ErrnoToStatusCode(errno), "mkdtemp failed");
  }
  VLOG(1) << "Created temporary directory '" << manager->runtime_dir_ << "'";

  sigset_t mask;
  if (sigfillset(&mask) < 0) {
    return Status(ErrnoToStatusCode(errno), "sigfillset failed");
  }
  if (sigprocmask(SIG_SETMASK, &mask, NULL) < 0) {
    return Status(ErrnoToStatusCode(errno), "sigprocmask failed");
  }
  VLOG(1) << "Blocked signals";

  manager->signal_fd_ = signalfd(-1, &mask, SFD_CLOEXEC | SFD_NONBLOCK);
  if (manager->signal_fd_ < 0) {
    return Status(ErrnoToStatusCode(errno), "signalfd failed");
  }
  VLOG(1) << "Created signalfd";
  return manager;
}

SandboxManager::~SandboxManager() {
  VLOG(1) << "Sandbox shutting down";
  for (const auto& [pid, sandbox] : sandboxes_) {
    sandbox->Kill();
    auto res = sandbox->AwaitResult().ToStatus();
    if (!res.ok()) {
      LOG(ERROR) << "Issue in closing sandbox: '" << res.ToString() << "'";
    }
  }
  if (!runtime_dir_.empty() && rmdir(runtime_dir_.c_str()) < 0) {
    LOG(ERROR) << "Failed to remove '" << runtime_dir_ << "'";
  }
  if (signal_fd_ >= 0 && close(signal_fd_) < 0) {
    LOG(ERROR) << "Failed to close signal fd '" << signal_fd_ << "'";
  }
}

Status SandboxManager::RunProcess(const std::vector<std::string>& argv,
                                  const std::map<int, int>& fds) {
  if (argv.empty()) {
    for (const auto& [fd_inner, fd_outer] : fds) {
      if (close(fd_outer) < 0) {
        LOG(ERROR) << "Failed to close '" << fd_inner << "'";
      }
    }
    return Status(StatusCode::kInvalidArgument, "Not enough arguments");
  }

  if (VLOG_IS_ON(1)) {
    std::stringstream process_stream;
    process_stream << "Launching executable with argv: [\n";
    for (const auto& arg : argv) {
      process_stream << "\t\"" << arg << "\",\n";
    }
    process_stream << "] with FD mapping: [\n";
    for (const auto& [fd_in, fd_out] : fds) {
      process_stream << '\t' << fd_in << " -> " << fd_out << ",\n";
    }
    process_stream << "]\n";
    VLOG(1) << process_stream.str();
  }

  auto exe = CleanPath(argv[0]);
  auto executor = std::make_unique<Executor>(exe, argv);

  // https://cs.android.com/android/platform/superproject/main/+/main:external/sandboxed-api/sandboxed_api/sandbox2/limits.h;l=116;drc=d451478e26c0352ecd6912461e867a1ae64b17f5
  // Default is 120 seconds
  executor->limits()->set_walltime_limit(absl::InfiniteDuration());
  // Default is 1024 seconds
  executor->limits()->set_rlimit_cpu(RLIM64_INFINITY);

  for (const auto& [fd_outer, fd_inner] : fds) {
    executor->ipc()->MapFd(fd_outer,
                           fd_inner);  // Will close `fd_outer` in this process
  }

  std::unique_ptr<Sandbox2> sandbox(
      new Sandbox2(std::move(executor), PolicyForExecutable(host_info_, exe)));
  if (!sandbox->RunAsync()) {
    return sandbox->AwaitResult().ToStatus();
  }

  auto pid = sandbox->pid();
  sandboxes_.emplace(pid, std::move(sandbox));

  return OkStatus();
}

bool SandboxManager::Running() const { return running_; }

Status SandboxManager::Iterate() {
  std::vector<pollfd> poll_fds;
  poll_fds.emplace_back(pollfd{
      .fd = signal_fd_,
      .events = POLLIN,
  });

  if (poll(poll_fds.data(), poll_fds.size(), /* timeout = */ 0) < 0) {
    return Status(ErrnoToStatusCode(errno), "failed to `poll`");
  }

  for (const auto& poll_fd : poll_fds) {
    if (poll_fd.revents == 0) {
      continue;
    }
    if (poll_fd.fd == signal_fd_) {
      auto status = HandleSignal();
      if (!status.ok()) {
        return status;
      }
    }
  }

  return OkStatus();
}

Status SandboxManager::HandleSignal() {
  signalfd_siginfo info;
  auto read_res = read(signal_fd_, &info, sizeof(info));
  if (read_res < 0) {
    return Status(ErrnoToStatusCode(errno), "read(signal_fd_, ...) failed");
  } else if (read_res == 0) {
    return Status(StatusCode::kInternal, "read(signal_fd_, ...) returned EOF");
  } else if (read_res != (ssize_t)sizeof(info)) {
    return Status(StatusCode::kInternal, "read(signal_fd_, ...) gave bad size");
  }
  VLOG(1) << "Received signal with signo '" << info.ssi_signo << "'";

  switch (info.ssi_signo) {
    case SIGHUP:
    case SIGINT:
    case SIGTERM:
      LOG(INFO) << "Received signal '" << info.ssi_signo << "', exiting";
      running_ = false;
      return OkStatus();
    case SIGCHLD:
      return HandleChildExited(info.ssi_pid);
    default:
      return Status(StatusCode::kInternal, "Received unexpected signal");
  }
}

Status SandboxManager::HandleChildExited(pid_t pid) {
  auto sandbox_it = sandboxes_.find(pid);
  if (sandbox_it == sandboxes_.end()) {
    return Status(StatusCode::kInvalidArgument, "No sandbox found with pid");
  }
  auto& sandbox = sandbox_it->second;
  auto ret = sandbox->AwaitResult().ToStatus();
  sandboxes_.erase(sandbox_it);
  if (sandboxes_.empty()) {
    LOG(INFO) << "No more sandboxes running, exiting";
    running_ = false;
  }
  return ret;
}

}  // namespace process_sandboxer
}  // namespace cuttlefish
