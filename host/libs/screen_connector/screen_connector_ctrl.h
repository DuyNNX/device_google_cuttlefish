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
  /**
   * An ad-hoc semaphore used to track the number of items in all queue
   */
  class ScreenConnectorCtrlSemaphore {
   public:
    ScreenConnectorCtrlSemaphore(const int init_val = 0)
        : count_{init_val}
    {}

    // called by the threads that consumes all of the multiple queues
    void SemWait() {
      std::unique_lock<std::mutex> lock(mtx_);
      cv_.wait(lock, [this]() -> bool {return this->count_ > 0;});
      --count_;
    }

    // called by each producer thread effectively, whenever an item is added
    void SemPost() {
      std::unique_lock<std::mutex> lock(mtx_);
      if (++count_ > 0) {
        cv_.notify_all();
      }
    }
   private:
    std::mutex mtx_;
    std::condition_variable cv_;
    int count_;
  };

 public:
  enum class ModeType {
    kAndroidMode,
    kConfUI_Mode
  };

  ScreenConnectorCtrl()
      : atomic_mode_(ModeType::kAndroidMode)
  {}

  /**
   * this method has atomic variable as well as mutex lock at the same
   * time for the following reason. This is called once per frame. Checking
   * atomic only isn't logically sufficient. Mutex lock itself is logically
   * sufficient but slow. Note that most of the time the mode is kAndroidMode.
   * This dicreases the mode flag (e.g. atomic_mode_) checking time by 70%+.
   *
   * There might be cases where the mode is being set kConfirmationUI mode but
   * WaitAndroidMode still returns kAndroidMode. The result does not do harm.
   * Either, Android frame processing thread will be pending for the new frame
   * or, (more likely) the thread creates one redundant frame before Confirmation
   * UI starts.
   *
   */
  void WaitAndroidMode() {
    if (atomic_mode_ == ModeType::kAndroidMode) {
      return ;
    }
    auto check = [this]() -> bool { return this->atomic_mode_ == ModeType::kAndroidMode; };
    std::unique_lock<std::mutex> lock(mode_mtx_);
    and_mode_cv_.wait(lock, check);
  }

  void SetMode(const ModeType mode) {
    std::lock_guard<std::mutex> lock(mode_mtx_);
    atomic_mode_ = mode;
    if (atomic_mode_ == ModeType::kAndroidMode) {
      and_mode_cv_.notify_all();
    }
  }

  auto GetMode() {
    std::lock_guard<std::mutex> lock(mode_mtx_);
    ModeType ret_val = atomic_mode_;
    return ret_val;
  }

  void SemWaitItem() {
    sem_.SemWait();
  }

  // Only called by the producers
  void SemPostItem() {
    sem_.SemPost();
  }

 private:
  std::mutex mode_mtx_;
  std::condition_variable and_mode_cv_;
  std::atomic<ModeType> atomic_mode_;

  // track the total number of items in all queues
  ScreenConnectorCtrlSemaphore sem_;
};

} // namespace cuttlefish
