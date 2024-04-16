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
#pragma once

#include <condition_variable>
#include <mutex>
#include <string>

namespace cuttlefish {

class EventNotifier {
 public:
  EventNotifier() : active_(false) {}

  void Notify() {
    auto lk = std::unique_lock(mutex_);
    if (!active_) {
      active_ = true;
      cv_.notify_one();
    }
  }

  // Waits until a notification is received or `timeout_seconds` seconds have
  // passed.
  void Wait(int timeout_seconds) {
    auto time = std::chrono::system_clock::now() +
                std::chrono::seconds(timeout_seconds);
    auto lk = std::unique_lock(mutex_);
    cv_.wait_until(lk, time, [&]() { return active_; });
  }

 private:
  std::mutex mutex_;
  std::condition_variable cv_;
  bool active_;
};

[[noreturn]] void EstablishAndMaintainConnection(
    const std::string& address, EventNotifier& adbd_start_notifier);

}  // namespace cuttlefish
