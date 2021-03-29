/*
 * Copyright (C) 2021 The Android Open Source Project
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

#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <optional>
#include <sstream>
#include <string>
#include <thread>

#include <android-base/logging.h>

#include "common/libs/confui/confui.h"
#include "host/commands/kernel_log_monitor/utils.h"
#include "host/libs/config/logging.h"

namespace cuttlefish {
namespace confui {

namespace thread {
// thread id to name
std::string GetName(const std::thread::id tid = std::this_thread::get_id());
std::optional<std::thread::id> GetId(const std::string& name);
void Set(const std::string& name, const std::thread::id tid);

class ThreadTracer;
std::shared_ptr<ThreadTracer> GetThreadTracer();

// will be removed after debugging.
// mostly for debugging. otherwise, the same as std::thread(...)
// create thread, and keep the name - thread id pair
class ThreadTracer {
  friend std::shared_ptr<ThreadTracer> GetThreadTracer();

 public:
  template <typename F, typename... Args>
  std::thread RunThread(const std::string& name, F&& f, Args&&... args) {
    auto th = std::thread(std::forward<F>(f), std::forward<Args>(args)...);
    if (name2id_.find(name) != name2id_.end()) {
      FATAL_("Thread name duplicated");
    }
    name2id_[name] = th.get_id();
    id2name_[th.get_id()] = name;
    DEBUG_(name, " thread started.");
    return th;
  }
  std::string Get(const std::thread::id id = std::this_thread::get_id());
  std::optional<std::thread::id> Get(const std::string& name);

  // add later on even though it wasn't started with RunThread
  // if tid is already added, update the name only
  void Set(const std::string& name, const std::thread::id tid);

 private:
  ThreadTracer() = default;
  std::map<std::thread::id, std::string> id2name_;
  std::map<std::string, std::thread::id> name2id_;
  std::mutex mtx_;
};

template <typename F, typename... Args>
std::thread RunThread(const std::string& name, F&& f, Args&&... args) {
  auto tracer = GetThreadTracer();
  return tracer->RunThread(name, std::forward<F>(f),
                           std::forward<Args>(args)...);
}

}  // namespace thread
}  // namespace confui
}  // namespace cuttlefish
