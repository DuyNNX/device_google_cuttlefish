/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include <memory>
#include <thread>
#include <condition_variable>
#include <mutex>
#include <atomic>
#include <functional>

namespace cuttlefish {

/**
 * mechanism to orchestrate concurrent executions of threads
 * that work for screen connector
 *
 * One thing is when any of wayland/socket-based connector or
 * confirmation UI has a frame, it should wake up the consumer
 * The two queues are separate, so the conditional variables,
 * etc, can't be in the queue
 */
class ScreenConnectorCtrl {
 public:
  ScreenConnectorCtrl()
      : q_not_empty(std::make_shared<std::mutex>()),
        mode_mtx(std::make_shared<std::mutex>()),
        atomic_mode_(kAndroidMode),
        mode_(kAndroidMode)
  {}

  template<typename F, typename... Args>
  void WaitAndroidMode(F&& f, Args&&... args) {
    if (atomic_mode_ == kAndroidMode) {
      return ;
    }
    auto check = [this]() -> bool { return this->mode_ == ScreenConnectorCtrl::kAndroidMode; };
    std::unique_lock<std::mutex> lock(*mode_mtx);
    while (!check()) {
      f(std::forward<Args>(args)...);
      and_mode_.wait(lock);
    }
  }

  void WaitAndroidMode() {
    static auto no_op = [](void) { return ; };
    WaitAndroidMode(no_op);
  }

  void SetMode(const int mode) {
    std::lock_guard<std::mutex> lock(*mode_mtx);
    atomic_mode_ = mode;
    mode_ = mode;
    if (mode_ == kAndroidMode) {
      and_mode_.notify_all();
    }
  }

  int GetMode() {
    std::lock_guard<std::mutex> lock(*mode_mtx);
    return mode_;
  }

  void WaitItem() {
    std::unique_lock<std::mutex> lock(*q_not_empty);
    q_not_empty_.wait(lock);
  }

  void SignalItem() {
    //        std::lock_guard<std::mutex> lock(*q_not_empty);
    q_not_empty_.notify_all();
  }

  using ModeType = int;
  static constexpr const ModeType kConfUI_Mode = 1;
  static constexpr const ModeType kAndroidMode = 2;
 private:
  std::shared_ptr<std::mutex> q_not_empty;
  std::shared_ptr<std::mutex> mode_mtx;
  std::condition_variable and_mode_;
  std::condition_variable q_not_empty_;
  std::atomic<ModeType> atomic_mode_;
  ModeType mode_;
  //  bool value_;
};

} // namespace cuttlefish
