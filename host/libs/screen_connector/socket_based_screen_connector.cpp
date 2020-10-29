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

#include "host/libs/screen_connector/socket_based_screen_connector.h"

#include <android-base/logging.h>

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

SocketBasedScreenConnector::SocketBasedScreenConnector(int frames_fd) {
  for (std::uint32_t i = 0; i < ScreenCount(); i++) {
    display_helpers_.emplace_back(new DisplayHelper(i));
  }

  screen_server_thread_ =
    std::thread([this, frames_fd]() { ServerLoop(frames_fd); });
}

SocketBasedScreenConnector::DisplayHelper::DisplayHelper(
    std::uint32_t display_number) : display_number_(display_number) {
  buffer_size_ = ScreenSizeInBytes(display_number);
  buffers_.resize(kNumBuffersPerDisplay * buffer_size_);
}

std::uint8_t* SocketBasedScreenConnector::DisplayHelper::GetReceiveBuffer() {
  return GetBuffer(receive_buffer_index_);
}

std::uint8_t* SocketBasedScreenConnector::DisplayHelper::GetBuffer(
    std::uint32_t buffer_index) {
  buffer_index %= kNumBuffersPerDisplay;
  return &buffers_[buffer_index * buffer_size_];
}

bool SocketBasedScreenConnector::DisplayHelper::OnFrameAfter(
    std::uint32_t frame_number,
    const FrameCallback& frame_callback) {
  std::unique_lock<std::mutex> lock(latest_frame_mutex_);
  while (latest_frame_number_ <= frame_number) {
    latest_frame_condition_.wait(lock);
  }

  std::uint8_t* latest_frame_buffer = GetBuffer(latest_frame_buffer_index_);
  frame_callback(display_number_, latest_frame_number_, latest_frame_buffer);
  return true;
}

void SocketBasedScreenConnector::DisplayHelper::BroadcastFrameReceived() {
  {
    std::lock_guard<std::mutex> lock(latest_frame_mutex_);
    latest_frame_buffer_index_ = receive_buffer_index_;
    latest_frame_number_++;

    receive_buffer_index_ = (receive_buffer_index_ + 1) % kNumBuffersPerDisplay;
  }
  latest_frame_condition_.notify_all();
}


bool SocketBasedScreenConnector::OnFrameAfter(
    std::uint32_t display_number,
    std::uint32_t frame_number,
    const FrameCallback& frame_callback) {
  CHECK_GE(display_helpers_.size(), display_number);

  std::unique_ptr<DisplayHelper>& display_helper =
    display_helpers_[display_number];

  return display_helper->OnFrameAfter(frame_number, frame_callback);
}

void SocketBasedScreenConnector::ServerLoop(int frames_fd) {
  if (frames_fd < 0) {
    LOG(FATAL) << "Invalid file descriptor: " << frames_fd;
    return;
  }
  auto server = SharedFD::Dup(frames_fd);
  close(frames_fd);
  if (!server->IsOpen()) {
    LOG(FATAL) << "Unable to dup screen server: " << server->StrError();
    return;
  }

  while (1) {
    LOG(DEBUG) << "Screen Connector accepting connections...";
    client_connection_ = SharedFD::Accept(*server);
    if (!client_connection_->IsOpen()) {
      LOG(ERROR) << "Disconnected fd returned from accept";
      continue;
    }
    ReportClientsConnected(have_clients_);
    while (client_connection_->IsOpen()) {
      uint32_t display_number = 0;
      if (client_connection_->Read(&display_number, sizeof(display_number)) < 0) {
        LOG(ERROR) << "Failed to read from hwcomposer: " << client_connection_->StrError();
        break;
      }

      int32_t size = 0;
      if (client_connection_->Read(&size, sizeof(size)) < 0) {
        LOG(ERROR) << "Failed to read from hwcomposer: " << client_connection_->StrError();
        break;
      }

      std::unique_ptr<DisplayHelper>& display_helper =
        display_helpers_[display_number];

      std::uint8_t* buff = display_helper->GetReceiveBuffer();
      while (size > 0) {
        auto read = client_connection_->Read(buff, size);
        if (read < 0) {
          LOG(ERROR) << "Failed to read from hwcomposer: " << client_connection_->StrError();
          client_connection_->Close();
          break;
        }
        size -= read;
        buff += read;
      }

      display_helper->BroadcastFrameReceived();
    }
  }
}

void SocketBasedScreenConnector::ReportClientsConnected(bool have_clients) {
  have_clients_ = have_clients;
  char buffer = have_clients ? 1 : 0;
  (void)client_connection_->Write(&buffer, sizeof(buffer));
}

} // namespace cuttlefish
