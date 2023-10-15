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

#include "host/commands/secure_env/worker_thread_loop_body.h"

#include "common/libs/fs/shared_select.h"

namespace cuttlefish {
namespace secure_env_impl {

void WorkerInnerLoop(std::function<bool()> f,
                     std::function<void()> re_exec_self,
                     SnapshotRunningFlag& running,
                     ReaderWriterLock& reader_writer_lock, SharedFD read_fd,
                     SharedFD suspend_event_fd,
                     std::function<void()> notify_suspended_cb) {
  while (true) {
    SharedFDSet event_and_read_fds;
    event_and_read_fds.Set(read_fd);
    event_and_read_fds.Set(suspend_event_fd);

    // blocking wait for running_ == true
    running.WaitRunning();
    int num_fds = Select(&event_and_read_fds, nullptr, nullptr, nullptr);
    if (num_fds < 0) {
      LOG(ERROR) << "Select() returned a negative value: " << num_fds
                 << ". Thus, restarting secure_env.";
      re_exec_self();
      abort();
    }

    if (!event_and_read_fds.IsSet(suspend_event_fd)) {
      // only read_fd
      auto reader_lock = std::move(reader_writer_lock.ReaderLockAcquire());
      auto process_result = f();
      if (!process_result) {
        // need to reset KeymasterResponder
        break;
      }
      continue;
    }

    eventfd_t value;
    if (!suspend_event_fd->IsOpen()) {
      LOG(ERROR) << "suspended eventfd is not open. Restarting secure_env";
      re_exec_self();
    }
    if (suspend_event_fd->EventfdRead(&value) != 0) {
      LOG(ERROR)
          << "Eventfd was set but failed to be read. Restarting secure_env";
      re_exec_self();
    }

    // event fd is set
    bool process_result = true;
    if (event_and_read_fds.IsSet(read_fd)) {
      if (f()) {
        process_result = false;
      }
    }
    // handle event fd now
    notify_suspended_cb();
    if (!process_result) {
      break;
    }
  }
}

}  // namespace secure_env_impl
}  // namespace cuttlefish
