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

#include "host/commands/cvd/interruptible_terminal.h"

#include "errno.h"

#include <android-base/scopeguard.h>

namespace cuttlefish {

InterruptibleTerminal::InterruptibleTerminal(SharedFD stdin_fd)
    : stdin_fd_(std::move(stdin_fd)), interrupt_event_fd_(SharedFD::Event()) {
  read_set_.Set(interrupt_event_fd_);
  read_set_.Set(stdin_fd_);
}

Result<void> InterruptibleTerminal::Interrupt() {
  std::unique_lock lock(terminal_mutex_);
  interrupted_ = true;
  if (owner_tid_) {
    CF_EXPECT_EQ(interrupt_event_fd_->EventfdWrite(1), 0,
                 interrupt_event_fd_->StrError());
  }
  readline_done_.wait(lock, [this]() { return owner_tid_ == std::nullopt; });
  { SharedFD discard = std::move(stdin_fd_); }
  return {};
}

// only up to one thread can call this function
Result<std::string> InterruptibleTerminal::ReadLine() {
  {
    std::lock_guard lock(terminal_mutex_);
    CF_EXPECT(interrupted_ == false, "Interrupted");
    CF_EXPECTF(owner_tid_ == std::nullopt,
               "This InterruptibleTerminal is already owned by {}",
               owner_tid_.value());
    CF_EXPECT(stdin_fd_->IsOpen(),
              "The copy of client stdin fd has been already closed.");
    owner_tid_ = std::this_thread::get_id();
  }
  std::string line_buf;
  while (true) {
    int num_fds = Select(&read_set_, nullptr, nullptr, nullptr);
    std::lock_guard lock(terminal_mutex_);
    auto return_action = android::base::ScopeGuard([this]() {
      owner_tid_ = std::nullopt;
      readline_done_.notify_one();
    });
    CF_EXPECT(interrupted_ == false, "Interrupted");
    CF_EXPECTF(num_fds > 0, "Select returns {} in user-input-taking routine.",
               num_fds);

    CF_EXPECTF(num_fds >= 0,
               "Select call to read the user input returned error: {}",
               strerror(errno));
    if (read_set_.IsSet(stdin_fd_)) {
      char c = 0;
      int total_cnt = 0;
      const int kMax = 2000;
      const char end_of_transmission = 4;
      while (auto n_read = stdin_fd_->Read(&c, sizeof(c)) && total_cnt < kMax) {
        LOG(ERROR) << "selector read " << n_read << " bytes: " << (int)c;
        if (c == '\n' || c == 0 || c == end_of_transmission) {
          return line_buf;
        }
        line_buf.append(1, c);
        total_cnt++;
      }
      return line_buf;
    }
    CF_EXPECT(read_set_.IsSet(interrupt_event_fd_));
    eventfd_t val;
    CF_EXPECT_EQ(interrupt_event_fd_->EventfdRead(&val), 0);
    return CF_ERR("Terminal input interrupted.");
  }
}

}  // namespace cuttlefish
