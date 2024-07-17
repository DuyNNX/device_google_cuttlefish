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

#include <fcntl.h>
#include <linux/prctl.h>
#include <linux/sched.h>
#include <signal.h>
#include <sys/eventfd.h>
#include <sys/prctl.h>
#include <sys/signalfd.h>
#include <sys/socket.h>
#include <sys/syscall.h>
#include <sys/un.h>
#include <sys/wait.h>
#include <unistd.h>

#include <memory>
#include <sstream>
#include <utility>

#include <absl/functional/bind_front.h>
#include <absl/log/log.h>
#include <absl/log/vlog_is_on.h>
#include <absl/status/status.h>
#include <absl/status/statusor.h>
#include <absl/strings/str_format.h>
#include <absl/strings/str_join.h>
#include "absl/strings/numbers.h"
#pragma clang diagnostic push
#pragma clang diagnostic ignored "-Wunused-parameter"
#include <sandboxed_api/sandbox2/executor.h>
#include <sandboxed_api/sandbox2/policy.h>
#include <sandboxed_api/sandbox2/sandbox2.h>
#include <sandboxed_api/util/path.h>
#pragma clang diagnostic pop

#include "host/commands/process_sandboxer/pidfd.h"
#include "host/commands/process_sandboxer/policies.h"
#include "host/commands/process_sandboxer/poll_callback.h"
#include "host/commands/process_sandboxer/proxy_common.h"

using absl::ErrnoToStatus;
using absl::OkStatus;
using absl::Status;
using absl::StatusCode;
using absl::StatusOr;
using absl::StrFormat;
using absl::StrJoin;
using sandbox2::Executor;
using sandbox2::Policy;
using sandbox2::Sandbox2;
using sapi::file::CleanPath;
using sapi::file::JoinPath;

namespace cuttlefish {
namespace process_sandboxer {

class SandboxManager::ManagedProcess {
 public:
  ManagedProcess(std::optional<int> client_fd, UniqueFd event_fd,
                 std::unique_ptr<Sandbox2> sandbox)
      : client_fd_(client_fd),
        event_fd_(std::move(event_fd)),
        sandbox_(std::move(sandbox)) {
    if (!sandbox_) {
      return;
    }
    waiter_thread_ = std::thread([this]() {
      sandbox_->AwaitResult().IgnoreResult();
      uint64_t buf = 1;
      if (write(event_fd_.Get(), &buf, sizeof(buf)) < 0) {
        PLOG(ERROR) << "Failed to write to eventfd";
      }
    });
  }
  ManagedProcess(ManagedProcess&) = delete;
  ~ManagedProcess() {
    if (!sandbox_) {
      return;
    }
    sandbox_->Kill();
    waiter_thread_.join();
    auto res = sandbox_->AwaitResult().ToStatus();
    if (!res.ok()) {
      LOG(ERROR) << "Issue in closing sandbox: '" << res.ToString() << "'";
    }
  }

  const std::optional<int>& ClientFd() const { return client_fd_; }
  int EventFd() const { return event_fd_.Get(); }

  StatusOr<uintptr_t> ExitCode() {
    if (sandbox_) {
      return sandbox_->AwaitResult().reason_code();
    }
    siginfo_t infop;
    if (waitid((idtype_t)3 /* P_PIDFD */, event_fd_.Get(), &infop, WEXITED) <
        0) {
      return ErrnoToStatus(errno, "`waitid` failed");
    }
    switch (infop.si_code) {
      case CLD_EXITED:
        return infop.si_status;
      case CLD_DUMPED:
      case CLD_KILLED:
        LOG(ERROR) << "Child killed by signal " << infop.si_code;
        return 255;
      default:
        LOG(ERROR) << "Unexpected si_code: " << infop.si_code;
        return 255;
    }
  }

 private:
  // TODO(schuffelen): Determine if pid reuse is an issue
  std::optional<int> client_fd_;
  UniqueFd event_fd_;
  std::thread waiter_thread_;
  std::unique_ptr<Sandbox2> sandbox_;
};

class SandboxManager::SocketClient {
 public:
  SocketClient(SandboxManager& manager, UniqueFd client_fd)
      : manager_(manager), client_fd_(std::move(client_fd)) {}
  SocketClient(SocketClient&) = delete;

  int ClientFd() const { return client_fd_.Get(); }

  Status HandleMessage() {
    auto message_status = Message::RecvFrom(client_fd_.Get());
    if (!message_status.ok()) {
      return message_status.status();
    }
    auto creds_status = UpdateCredentials(message_status->Credentials());
    if (!creds_status.ok()) {
      return creds_status;
    }

    /* This handshake process is to reliably build a `pidfd` based on the pid
     * supplied in the process `ucreds`, through the following steps:
     * 1. Proxy process opens a socket and sends an opening message.
     * 2. Server receives opening message with a kernel-validated `ucreds`
     *    containing the outside-sandbox pid.
     * 3. Server opens a pidfd matching this pid.
     * 4. Server sends a message to the client with some unique data.
     * 5. Client responds with the unique data.
     * 6. Server validates the unique data and credentials match.
     * 7. Server launches a possible sandboxed subprocess based on the pidfd and
     *    /proc/{pid}/
     *
     * Step 5 builds confidence that the pidfd opened in step 3 still
     * corresponds to the client sending messages on the client socket. The
     * pidfd and /proc/{pid} data provide everything necessary to launch the
     * subprocess.
     */
    auto& message = message_status->Data();
    switch (client_state_) {
      case ClientState::kInitial: {
        if (message != "hello") {
          auto error = StrFormat("Expected 'hello', got '%v'", message);
          return Status(StatusCode::kInternal, error);
        }
        pingback_ = std::chrono::steady_clock::now().time_since_epoch().count();
        auto stat = SendStringMsg(client_fd_.Get(), std::to_string(pingback_));
        if (stat.ok()) {
          client_state_ = ClientState::kPingback;
        }
        return stat.status();
      }
      case ClientState::kPingback: {
        size_t compare;
        if (!absl::SimpleAtoi(message, &compare)) {
          auto error = StrFormat("Expected integer, got '%v'", message);
          return Status(StatusCode::kInternal, error);
        } else if (compare != pingback_) {
          auto err = StrFormat("Bad pingback '%v' != '%v'", compare, pingback_);
          return Status(StatusCode::kInternal, err);
        }
        client_state_ = ClientState::kWaitingForExit;
        return LaunchProcess();
      }
      case ClientState::kWaitingForExit:
        return Status(StatusCode::kInternal, "Not accepting further messages");
    }
  }

  Status SendExitCode(int code) {
    auto send_exit_status = SendStringMsg(client_fd_.Get(), "exit");
    if (!send_exit_status.ok()) {
      return send_exit_status.status();
    }

    return SendStringMsg(client_fd_.Get(), std::to_string(code)).status();
  }

 private:
  enum class ClientState { kInitial, kPingback, kWaitingForExit };

  Status UpdateCredentials(const std::optional<ucred>& credentials) {
    if (!credentials) {
      return Status(StatusCode::kInvalidArgument, "got message without creds");
    } else if (!credentials_) {
      credentials_ = credentials;
    } else if (credentials_->pid != credentials->pid) {
      LOG(ERROR) << "pid changed from '" << credentials_->pid << "' to '"
                 << credentials->pid << "'";
      return Status(StatusCode::kPermissionDenied, "pid changed");
    } else if (credentials_->uid != credentials->uid) {
      return Status(StatusCode::kPermissionDenied, "uid changed");
    } else if (credentials_->gid != credentials->gid) {
      return Status(StatusCode::kPermissionDenied, "gid changed");
    }
    if (!pid_fd_) {
      auto pid_fd = PidFd::Create(credentials_->pid);
      if (!pid_fd.ok()) {
        return pid_fd.status();
      }
      pid_fd_ = std::move(*pid_fd);
    }
    return OkStatus();
  }

  Status LaunchProcess() {
    if (!pid_fd_) {
      return Status(StatusCode::kInternal, "missing pid_fd_");
    }
    auto argv = pid_fd_->Argv();
    if (!argv.ok()) {
      return argv.status();
    }
    auto fds = pid_fd_->AllFds();
    if (!fds.ok()) {
      return fds.status();
    }
    return manager_.RunProcess(client_fd_.Get(), std::move(*argv),
                               std::move(*fds));
  }

  SandboxManager& manager_;
  UniqueFd client_fd_;
  std::optional<ucred> credentials_;
  std::unique_ptr<PidFd> pid_fd_;

  ClientState client_state_ = ClientState::kInitial;
  size_t pingback_;
};

StatusOr<std::unique_ptr<SandboxManager>> SandboxManager::Create(
    HostInfo host_info) {
  std::unique_ptr<SandboxManager> manager(new SandboxManager());
  manager->host_info_ = std::move(host_info);
  manager->runtime_dir_ =
      absl::StrFormat("/tmp/sandbox_manager.%u.XXXXXX", getpid());
  if (mkdtemp(manager->runtime_dir_.data()) == nullptr) {
    return ErrnoToStatus(errno, "mkdtemp failed");
  }
  VLOG(1) << "Created temporary directory '" << manager->runtime_dir_ << "'";

  sigset_t mask;
  if (sigfillset(&mask) < 0) {
    return ErrnoToStatus(errno, "sigfillset failed");
  }
  // TODO(schuffelen): Explore interaction between catching SIGCHLD and sandbox2
  if (sigdelset(&mask, SIGCHLD) < 0) {
    return ErrnoToStatus(errno, "sigdelset failed");
  }
  if (sigprocmask(SIG_SETMASK, &mask, NULL) < 0) {
    return ErrnoToStatus(errno, "sigprocmask failed");
  }
  VLOG(1) << "Blocked signals";

  manager->signal_fd_.Reset(signalfd(-1, &mask, SFD_CLOEXEC | SFD_NONBLOCK));
  if (manager->signal_fd_.Get() < 0) {
    return ErrnoToStatus(errno, "signalfd failed");
  }
  VLOG(1) << "Created signalfd";

  manager->server_fd_.Reset(socket(AF_UNIX, SOCK_SEQPACKET | SOCK_CLOEXEC, 0));
  if (manager->server_fd_.Get() < 0) {
    return ErrnoToStatus(errno, "`socket` failed");
  }
  sockaddr_un socket_name = {
      .sun_family = AF_UNIX,
  };
  std::snprintf(socket_name.sun_path, sizeof(socket_name.sun_path), "%s",
                manager->ServerSocketOutsidePath().c_str());
  auto sockname_ptr = reinterpret_cast<sockaddr*>(&socket_name);
  if (bind(manager->server_fd_.Get(), sockname_ptr, sizeof(socket_name)) < 0) {
    return ErrnoToStatus(errno, "`bind` failed");
  }

  int enable = 1;
  if (setsockopt(manager->server_fd_.Get(), SOL_SOCKET, SO_PASSCRED, &enable,
                 sizeof(enable)) < 0) {
    return ErrnoToStatus(errno, "`setsockopt(..., SO_PASSCRED, ...)` failed");
  }

  if (listen(manager->server_fd_.Get(), 10) < 0) {
    return ErrnoToStatus(errno, "`listen` failed");
  }

  return manager;
}

SandboxManager::~SandboxManager() {
  VLOG(1) << "Sandbox shutting down";
  if (!runtime_dir_.empty()) {
    if (unlink(ServerSocketOutsidePath().c_str()) < 0) {
      PLOG(ERROR) << "`unlink` failed";
    }
    if (rmdir(runtime_dir_.c_str()) < 0) {
      PLOG(ERROR) << "Failed to remove '" << runtime_dir_ << "'";
    }
  }
}

Status SandboxManager::RunProcess(std::optional<int> client_fd,
                                  const std::vector<std::string>& argv,
                                  std::vector<std::pair<UniqueFd, int>> fds) {
  if (argv.empty()) {
    return Status(StatusCode::kInvalidArgument, "Not enough arguments");
  }
  bool stdio_mapped[3] = {false, false, false};
  for (const auto& [input_fd, target_fd] : fds) {
    if (0 <= target_fd && target_fd <= 2) {
      stdio_mapped[target_fd] = true;
    }
  }
  // If stdio is not filled in, file descriptors opened by the target process
  // may occupy the standard stdio positions. This can cause unexpected
  for (int i = 0; i <= 2; i++) {
    if (stdio_mapped[i]) {
      continue;
    }
    auto& [stdio_dup, stdio] = fds.emplace_back(dup(i), i);
    if (stdio_dup.Get() < 0) {
      return ErrnoToStatus(errno, "Failed to `dup` stdio descriptor");
    }
  }
  auto exe = CleanPath(argv[0]);
  // TODO(schuffelen): Introduce an allow-list for executables to run outside
  // any sandbox.
  auto policy = PolicyForExecutable(host_info_, ServerSocketOutsidePath(), exe);
  if (policy) {
    return RunSandboxedProcess(client_fd, argv, std::move(fds),
                               std::move(policy));
  } else {
    return RunProcessNoSandbox(client_fd, argv, std::move(fds));
  }
}

Status SandboxManager::RunSandboxedProcess(
    std::optional<int> client_fd, const std::vector<std::string>& argv,
    std::vector<std::pair<UniqueFd, int>> fds, std::unique_ptr<Policy> policy) {
  if (VLOG_IS_ON(1)) {
    std::stringstream process_stream;
    process_stream << "Launching executable with argv: [\n";
    for (const auto& arg : argv) {
      process_stream << "\t\"" << arg << "\",\n";
    }
    process_stream << "] with FD mapping: [\n";
    for (const auto& [fd_in, fd_out] : fds) {
      process_stream << '\t' << fd_in.Get() << " -> " << fd_out << ",\n";
    }
    process_stream << "]\n";
    VLOG(1) << process_stream.str();
  }

  auto exe = CleanPath(argv[0]);
  auto executor = std::make_unique<Executor>(exe, argv);
  executor->set_cwd(host_info_.runtime_dir);

  // https://cs.android.com/android/platform/superproject/main/+/main:external/sandboxed-api/sandboxed_api/sandbox2/limits.h;l=116;drc=d451478e26c0352ecd6912461e867a1ae64b17f5
  // Default is 120 seconds
  executor->limits()->set_walltime_limit(absl::InfiniteDuration());
  // Default is 1024 seconds
  executor->limits()->set_rlimit_cpu(RLIM64_INFINITY);

  for (auto& [fd_outer, fd_inner] : fds) {
    // Will close `fd_outer` in this process
    executor->ipc()->MapFd(fd_outer.Release(), fd_inner);
  }

  UniqueFd event_fd(eventfd(0, EFD_CLOEXEC));
  if (event_fd.Get() < 0) {
    return ErrnoToStatus(errno, "`eventfd` failed");
  }

  auto sbx = std::make_unique<Sandbox2>(std::move(executor), std::move(policy));
  if (!sbx->RunAsync()) {
    return sbx->AwaitResult().ToStatus();
  }

  // A pidfd over the sandbox is another option, but there are two problems:
  //
  // 1. There's a race between launching the sandbox and opening the pidfd. If
  // the sandboxed process exits too quickly, the monitor thread in sandbox2
  // could reap it and another process could reuse the pid before `pidfd_open`
  // runs. Sandbox2 could produce a pidfd itself using `CLONE_PIDFD`, but it
  // does not do this at the time of writing.
  //
  // 2. The sandbox could outlive its top-level process. It's not clear to me if
  // sandbox2 allows this in practice, but `AwaitResult` could theoretically
  // wait on subprocesses of the original sandboxed process as well.
  //
  // To deal with these concerns, we use another thread blocked on AwaitResult
  // that signals the eventfd when sandbox2 says the sandboxed process has
  // exited.

  sandboxes_.emplace_back(
      new ManagedProcess(client_fd, std::move(event_fd), std::move(sbx)));

  return OkStatus();
}

Status SandboxManager::RunProcessNoSandbox(
    std::optional<int> client_fd, const std::vector<std::string>& argv,
    std::vector<std::pair<UniqueFd, int>> fds) {
  int pidfd;
  clone_args args_for_clone = clone_args{
      .flags = CLONE_PIDFD,
      .pidfd = reinterpret_cast<std::uintptr_t>(&pidfd),
  };

  long res = syscall(SYS_clone3, &args_for_clone, sizeof(args_for_clone));
  if (res < 0) {
    auto error = StrFormat("clone3 failed: argv=['%v']", StrJoin(argv, "','"));
    return ErrnoToStatus(errno, error);
  } else if (res > 0) {
    VLOG(1) << res << ": Running w/o sandbox ['" << StrJoin(argv, "','") << "]";
    sandboxes_.emplace_back(
        new ManagedProcess(client_fd, UniqueFd(pidfd), nullptr));
    return OkStatus();
  }

  /* Duplicate every input in `fds` into a range higher than the highest output
   * in `fds`, in case there is any overlap between inputs and outputs. */
  int minimum_backup_fd = -1;
  for (const auto& [my_fd, target_fd] : fds) {
    if (target_fd + 1 > minimum_backup_fd) {
      minimum_backup_fd = target_fd + 1;
    }
  }

  std::unordered_map<int, int> backup_mapping;
  for (const auto& [my_fd, target_fd] : fds) {
    int backup = fcntl(my_fd.Get(), F_DUPFD, minimum_backup_fd);
    PCHECK(backup >= 0) << "fcntl(..., F_DUPFD) failed";
    int flags = fcntl(backup, F_GETFD);
    PCHECK(flags >= 0) << "fcntl(..., F_GETFD failed";
    flags &= FD_CLOEXEC;
    PCHECK(fcntl(backup, F_SETFD, flags) >= 0) << "fcntl(..., F_SETFD failed";
    backup_mapping[backup] = target_fd;
  }

  for (const auto& [backup_fd, target_fd] : backup_mapping) {
    // dup2 always unsets FD_CLOEXEC
    PCHECK(dup2(backup_fd, target_fd) >= 0) << "dup2 failed";
  }

  std::vector<std::string> argv_clone = argv;
  std::vector<char*> argv_cstr;
  for (auto& arg : argv_clone) {
    argv_cstr.emplace_back(arg.data());
  }
  argv_cstr.emplace_back(nullptr);

  if (prctl(PR_SET_PDEATHSIG, SIGHUP) < 0) {  // Die when parent dies
    PLOG(FATAL) << "prctl failed";
  }

  execv(argv_cstr[0], argv_cstr.data());

  PLOG(FATAL) << "execv failed";
}

bool SandboxManager::Running() const { return running_; }

Status SandboxManager::Iterate() {
  PollCallback poll_cb;

  poll_cb.Add(signal_fd_.Get(), bind_front(&SandboxManager::Signalled, this));
  poll_cb.Add(server_fd_.Get(), bind_front(&SandboxManager::NewClient, this));

  for (auto it = sandboxes_.begin(); it != sandboxes_.end(); it++) {
    int fd = (*it)->EventFd();
    poll_cb.Add(fd, bind_front(&SandboxManager::ProcessExit, this, it));
  }
  for (auto it = clients_.begin(); it != clients_.end(); it++) {
    int fd = (*it)->ClientFd();
    poll_cb.Add(fd, bind_front(&SandboxManager::ClientMessage, this, it));
  }

  return poll_cb.Poll();
}

Status SandboxManager::Signalled(short revents) {
  if (revents != POLLIN) {
    running_ = false;
    return Status(StatusCode::kInternal, "signalfd exited");
  }
  signalfd_siginfo info;
  auto read_res = read(signal_fd_.Get(), &info, sizeof(info));
  if (read_res < 0) {
    return ErrnoToStatus(errno, "`read(signal_fd_, ...)` failed");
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
    default:
      return Status(StatusCode::kInternal, "Received unexpected signal");
  }
}

Status SandboxManager::NewClient(short revents) {
  if (revents != POLLIN) {
    running_ = false;
    return Status(StatusCode::kInternal, "server socket exited");
  }
  UniqueFd client(accept4(server_fd_.Get(), nullptr, nullptr, SOCK_CLOEXEC));
  if (client.Get() < 0) {
    return ErrnoToStatus(errno, "`accept` failed");
  }
  clients_.emplace_back(new SocketClient(*this, std::move(client)));
  return OkStatus();
}

Status SandboxManager::ProcessExit(SandboxManager::SboxIter it, short revents) {
  if ((*it)->ClientFd()) {
    int client_fd = *(*it)->ClientFd();
    for (auto& client : clients_) {
      if (client->ClientFd() != client_fd) {
        continue;
      }
      auto exit_code = (*it)->ExitCode();
      if (!exit_code.ok()) {
        LOG(ERROR) << exit_code.status();
      }
      // TODO(schuffelen): Forward more complete exit information
      auto send_res = client->SendExitCode(exit_code.value_or(254));
      if (!send_res.ok()) {
        return send_res;
      }
    }
  }
  sandboxes_.erase(it);
  static const constexpr char kErr[] = "eventfd exited";
  return revents == POLLIN ? OkStatus() : Status(StatusCode::kInternal, kErr);
}

Status SandboxManager::ClientMessage(SandboxManager::ClientIter it, short rev) {
  if (rev == POLLIN) {
    return (*it)->HandleMessage();
  }
  clients_.erase(it);
  return Status(StatusCode::kInternal, "client dropped file descriptor");
}

std::string SandboxManager::ServerSocketOutsidePath() const {
  return JoinPath(runtime_dir_, "/", "server.sock");
}

}  // namespace process_sandboxer
}  // namespace cuttlefish
