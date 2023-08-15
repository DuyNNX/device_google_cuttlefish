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
#include <cstdint>
#include <iterator>
#include <memory>
#include <mutex>
#include <vector>
#define LOG_TAG "VsockCameraServer"
#include "vsock_camera_server.h"
#include <cutils/properties.h>
#include <log/log.h>

namespace android {

  static constexpr auto kMessageStart =
      "VIRTUAL_DEVICE_START_CAMERA_SESSION";
  // static constexpr auto kMessageStop = "VIRTUAL_DEVICE_STOP_CAMERA_SESSION";

bool containsValidSettings(const VsockCameraServerSettings& settings) {
  return settings.width > 0 && settings.height > 0 && settings.frame_rate > 0.0;
}

bool readSettingsFromJson(VsockCameraServerSettings& settings,
                          const Json::Value& json) {
  VsockCameraServerSettings new_settings;
  new_settings.width = json["width"].asInt();
  new_settings.height = json["height"].asInt();
  new_settings.frame_rate = json["frame_rate"].asDouble();
  if (containsValidSettings(new_settings)) {
    settings = new_settings;
    return true;
  } else {
    return false;
  }
}

VsockCameraServer::VsockCameraServer() {
  ALOGI("%s: Create server", __FUNCTION__);
  initialize();
}

VsockCameraServer::~VsockCameraServer() {
  ALOGI("%s: Destroy server", __FUNCTION__);
  stop();
}

void VsockCameraServer::initialize() {
  ALOGI("%s: Initialize server", __FUNCTION__);
  connection_ = std::make_shared<cuttlefish::VsockServerConnection>();
  constexpr static const auto camera_port_property =
        "ro.boot.vsock_camera_port";
  constexpr static const auto camera_cid_property =
      "ro.boot.vsock_camera_cid";
    int port = property_get_int32(camera_port_property, -1);
    int cid = property_get_int32(camera_cid_property, -1);
    if (port > 0) {
      start(port, cid);
    }
}

void VsockCameraServer::start(unsigned int port, unsigned int cid) {
  stop();
  is_running_ = true;
  server_thread_ = std::thread([this, port, cid] { serverLoop(port, cid); });
}

void VsockCameraServer::stop() {
  // connection_->ServerShutdown();
  is_running_ = false;
  if (server_thread_.joinable()) {
    server_thread_.join();
  }
}

bool VsockCameraServer::writeJsonEventMessage(const std::string& message) {
  Json::Value json_message;
  json_message["event"] = message;
  return connection_ && connection_->WriteMessage(json_message);
}

void VsockCameraServer::setConnectedCallback(callback_t callback) {
  connected_callback_ = callback;
  std::lock_guard<std::mutex> lock(settings_mutex_);
  if (callback && connection_->IsConnected() &&
      containsValidSettings(settings_)) {
    callback(connection_, settings_);
  }
}

void VsockCameraServer::serverLoop(unsigned int port, unsigned int cid) {
  while (is_running_.load()) {
    if (!connection_->IsConnected()) {
      this->connect(port, cid);
    }
    updateFrame();
  }
  ALOGI("%s: Exiting", __FUNCTION__);
}

void VsockCameraServer::connect(unsigned int port, unsigned int cid) {
    ALOGI("%s: Accepting connections...", __FUNCTION__);
    if (connection_->Connect(port, cid)) {
      auto json_settings = connection_->ReadJsonMessage();
      VsockCameraServerSettings settings;
      if (readSettingsFromJson(settings, json_settings)) {
        std::lock_guard<std::mutex> lock(settings_mutex_);
        settings_ = settings;
        if (connected_callback_) {
          connected_callback_(connection_, settings);
        }
        writeJsonEventMessage(kMessageStart);
        ALOGI("%s: Client connected", __FUNCTION__);
      } else {
        ALOGE("%s: Could not read settings", __FUNCTION__);
      }
    } else {
      ALOGE("%s: Accepting connections failed", __FUNCTION__);
    }
}

void VsockCameraServer::updateFrame() {
    if (!connection_->IsConnected()) {
      return;
    }

    std::shared_ptr<std::vector<char>> next_frame = std::make_shared<std::vector<char>>();
    if (connection_->ReadMessage(*next_frame)) {
      std::lock_guard<std::mutex> settings_lock(settings_mutex_);
      if (framesizeMatches(settings_.width, settings_.height, next_frame->size())) {
        std::lock_guard<std::mutex> lock(frame_mutex_);
        current_frame_ = next_frame;
      } else {
        ALOGE("%s: Unexpected data of %zu bytes", __FUNCTION__,
              next_frame->size());
      }
    }
}

bool VsockCameraServer::framesizeMatches(uint32_t width, uint32_t height, uint32_t size) {
  return size == 3 * width * height / 2;
}

std::shared_ptr<std::vector<char>> VsockCameraServer::getFrame(VsockCameraServerSettings &settings) {
  std::lock_guard<std::mutex> settings_lock(settings_mutex_);
  std::lock_guard<std::mutex> lock(frame_mutex_);
  settings = settings_;
  return current_frame_;
}

}
