/*
 * Copyright (C) 2018 The Android Open Source Project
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

#include <sys/types.h>
#include <sys/wait.h>

#include <assert.h>
#include <errno.h>
#include <signal.h>
#include <stdio.h>

#include <map>

#include <android-base/logging.h>

#include "common/libs/fs/shared_select.h"
#include "host/commands/run_cvd/process_monitor.h"

namespace cuttlefish {

ProcessMonitor::ProcessMonitor() {
  monitor_thread_running_ = true;
  monitor_thread_ = std::thread([this]() { MonitorRoutine(); });
}

void ProcessMonitor::StartSubprocess(Command cmd, OnSocketReadyCb callback) {
  cuttlefish::SubprocessOptions options;
  options.InGroup(true);
  auto proc = cmd.Start(options);
  if (!proc.Started()) {
    LOG(ERROR) << "Failed to start process";
    return;
  }
  MonitorExistingSubprocess(std::move(cmd), std::move(proc), callback);
}

void ProcessMonitor::MonitorExistingSubprocess(Command cmd, Subprocess proc,
                                               OnSocketReadyCb callback) {
  std::lock_guard<std::mutex> lock(processes_mutex_);
  monitored_processes_.push_back(MonitorEntry());
  auto& entry = monitored_processes_.back();
  entry.cmd.reset(new Command(std::move(cmd)));
  entry.proc.reset(new Subprocess(std::move(proc)));
  entry.on_control_socket_ready_cb = callback;
}

bool ProcessMonitor::StopMonitoredProcesses() {
  bool result = true;
  {
    std::lock_guard<std::mutex> lock(processes_mutex_);
    monitor_thread_running_ = false;
    // Processes were started in the order they appear in the vector, stop them in
    // reverse order for symmetry.
    for (auto entry_it = monitored_processes_.rbegin();
        entry_it != monitored_processes_.rend(); ++entry_it) {
      auto& entry = *entry_it;
      result = result && entry.proc->Stop();
    }
  }
  monitor_thread_.join();
  return result;
}

bool ProcessMonitor::RestartOnExitCb(MonitorEntry* entry, int wstatus) {
  // Make sure the process actually exited
  char buffer[16];
  auto bytes_read = entry->proc->control_socket()->Read(buffer, sizeof(buffer));
  if (bytes_read > 0) {
    LOG(WARNING) << "Subprocess " << entry->cmd->GetShortName() << " wrote "
                 << bytes_read
                 << " bytes on the control socket, this is unexpected";
    // The process may not have exited, continue monitoring without restarting
    return true;
  }

  LOG(INFO) << "Detected exit of monitored subprocess";
  // Make sure the subprocess isn't left in a zombie state, and that the
  // pid is logged
  if (WIFEXITED(wstatus)) {
    LOG(INFO) << "Subprocess " << entry->cmd->GetShortName() << " ("
              << entry->proc->pid()
              << ") has exited with exit code " << WEXITSTATUS(wstatus);
  } else if (WIFSIGNALED(wstatus)) {
    LOG(ERROR) << "Subprocess " << entry->cmd->GetShortName() << " ("
                << entry->proc->pid()
               << ") was interrupted by a signal: " << WTERMSIG(wstatus);
  } else {
    LOG(INFO) << "subprocess " << entry->cmd->GetShortName() << " ("
              << entry->proc->pid()
              << ") has exited for unknown reasons";
  }
  cuttlefish::SubprocessOptions options;
  options.WithControlSocket(true);
  entry->proc.reset(new Subprocess(entry->cmd->Start(options)));
  return true;
}

bool ProcessMonitor::DoNotMonitorCb(MonitorEntry*, int) { return false; }

void ProcessMonitor::MonitorRoutine() {
  LOG(DEBUG) << "Started monitoring subprocesses";
  while (true) {
    {
      std::lock_guard<std::mutex> lock(processes_mutex_);
      if (!(monitor_thread_running_ || monitored_processes_.size() > 0)) {
        break;
      }
    }
    int wstatus = 0;
    pid_t exited = wait(&wstatus);
    if (!(WIFEXITED(wstatus) || WIFSIGNALED(wstatus))) {
      continue;
    }
    std::lock_guard<std::mutex> lock(processes_mutex_);
    bool process_found = false;
    for (auto it = monitored_processes_.begin(); it != monitored_processes_.end(); it++) {
      if (it->proc->pid() != exited) {
        continue;
      }
      process_found = true;
      bool keep_monitoring =
          monitor_thread_running_ && it->on_control_socket_ready_cb(&(*it), wstatus);
      if (!keep_monitoring) {
        monitored_processes_.erase(it);
      }
      break;
    }
    if (!process_found) {
      if (WIFEXITED(wstatus)) {
        LOG(INFO) << "Unknown subprocess " << exited
                  << " has exited with exit code " << WEXITSTATUS(wstatus);
      } else if (WIFSIGNALED(wstatus)) {
        LOG(INFO) << "Unknown subprocess " << exited
                  << " was interrupted by a signal: " << WTERMSIG(wstatus);
      } else {
        LOG(INFO) << "Unknown subprocess " << exited
                  << " has exited for unknown reasons";
      }
    }
  }
  LOG(DEBUG) << "Done monitoring subprocesses";
}

}  // namespace cuttlefish
