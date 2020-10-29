/*
 * Copyright (C) 2019 The Android Open Source Project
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

#include "host/libs/screen_connector/screen_connector.h"

#include <atomic>
#include <cinttypes>
#include <condition_variable>
#include <mutex>
#include <thread>
#include <vector>

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

class SocketBasedScreenConnector : public ScreenConnector {
 public:
  explicit SocketBasedScreenConnector(int frames_fd);

  bool OnFrameAfter(std::uint32_t display_number,
                    std::uint32_t frame_number,
                    const FrameCallback& frame_callback) override;

  void ReportClientsConnected(bool have_clients) override;

 private:
  void ServerLoop(int frames_fd);

  class DisplayHelper {
   public:
    DisplayHelper(std::uint32_t display_number);

    DisplayHelper(const DisplayHelper&) = delete;
    DisplayHelper& operator=(const DisplayHelper&) = delete;

    DisplayHelper(DisplayHelper&&) = delete;
    DisplayHelper& operator=(DisplayHelper&&) = delete;

    bool OnFrameAfter(std::uint32_t frame_number,
                      const FrameCallback& frame_callback);

    std::uint8_t* GetReceiveBuffer();

    void BroadcastFrameReceived();

   private:
    std::uint8_t* GetBuffer(std::uint32_t index);

    static constexpr std::uint32_t kNumBuffersPerDisplay = 4;

    std::uint32_t display_number_ = 0;

    std::size_t buffer_size_ = 0;
    std::vector<std::uint8_t> buffers_;

    std::uint32_t receive_buffer_index_ = 0;

    std::mutex latest_frame_mutex_;
    std::condition_variable latest_frame_condition_;
    std::uint32_t latest_frame_number_ = 0;
    std::uint32_t latest_frame_buffer_index_ = 0;
  };

  std::thread screen_server_thread_;
  cuttlefish::SharedFD client_connection_;
  bool have_clients_ = false;
  std::vector<std::unique_ptr<DisplayHelper>> display_helpers_;
};

} // namespace cuttlefish
