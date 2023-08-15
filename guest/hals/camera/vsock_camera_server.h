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
#include <atomic>
#include <array>
#include <memory>
#include <thread>
#include <unordered_map>
#include "vsock_connection.h"

namespace android {

struct VsockCameraServerSettings {
  uint32_t width;
  uint32_t height;
  uint32_t frame_rate;
};

class VsockCameraServer {
 public:
  VsockCameraServer();
  ~VsockCameraServer();

  VsockCameraServer(const VsockCameraServer&) = delete;
  VsockCameraServer& operator=(const VsockCameraServer&) = delete;

  bool isRunning() const { return is_running_.load(); }
  void start(unsigned int port, unsigned int cid);
  void stop();
  void initialize();

  using callback_t =
      std::function<void(std::shared_ptr<cuttlefish::VsockConnection>,
                         struct VsockCameraServerSettings)>;
  void setConnectedCallback(callback_t callback);
  std::shared_ptr<std::vector<char>> getFrame(VsockCameraServerSettings &settings);

 private:
  void serverLoop(unsigned int port, unsigned int cid);
  bool framesizeMatches(uint32_t width, uint32_t height, uint32_t size);
  void connect(unsigned int port, unsigned int cid);
  void updateFrame();
  bool writeJsonEventMessage(const std::string& message);

  std::thread server_thread_;
  std::atomic<bool> is_running_;
  std::shared_ptr<cuttlefish::VsockServerConnection> connection_;
  std::mutex settings_mutex_;
  std::mutex frame_mutex_;

  std::shared_ptr<std::vector<char>> current_frame_;
  VsockCameraServerSettings settings_;
  callback_t connected_callback_;
};

}
