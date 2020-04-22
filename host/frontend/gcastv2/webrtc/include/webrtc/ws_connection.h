//
// Copyright (C) 2020 The Android Open Source Project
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
//

#pragma once

#include <string.h>

#include <deque>
#include <functional>
#include <map>
#include <memory>
#include <mutex>
#include <string>
#include <thread>
#include <vector>

#include "libwebsockets.h"

class WsConnectionObserver {
  public:
  virtual ~WsConnectionObserver() = default;
  virtual void OnOpen() = 0;
  virtual void OnClose() = 0;
  virtual void OnError(const std::string& error) = 0;
  virtual void OnReceive(const uint8_t* msg, size_t length, bool is_binary) = 0;
};

class WsConnection {
 public:
  enum class Security {
    kInsecure,
    kAllowSelfSigned,
    kStrict,
  };
  using OpenCb = std::function<void()>;
  using CloseCb = std::function<void()>;
  using ErrorCb = std::function<void(const std::string&)>;
  using ReceiveCb = std::function<void(const uint8_t*, size_t, bool)>;
  static std::shared_ptr<WsConnection> Create(int port, const std::string& addr,
                                              const std::string& path,
                                              Security secure);

  ~WsConnection();

  void SetObserver(std::weak_ptr<WsConnectionObserver> observer);

  void Connect();

  bool Send(const uint8_t* data, size_t len, bool binary = false);

  int port() const { return port_; }
  const std::string& address() const { return addr_; }
  const std::string& path() const { return path_; }
  Security security() const { return security_; }

 private:
  struct ExtendedSul {
    lws_sorted_usec_list_t sul;
    std::weak_ptr<WsConnection> weak_this;
  };

  struct WsBuffer {
    WsBuffer() = default;
    WsBuffer(const uint8_t* data, size_t len, bool binary)
        : buffer_(LWS_PRE + len), is_binary_(binary) {
      memcpy(&buffer_[LWS_PRE], data, len);
    }

    uint8_t* data() { return &buffer_[LWS_PRE]; }
    bool is_binary() const { return is_binary_; }
    size_t size() const { return buffer_.size() - LWS_PRE; }

   private:
    std::vector<uint8_t> buffer_;
    bool is_binary_;
  };

  static int LwsCallback(struct lws* wsi, enum lws_callback_reasons reason,
                         void* user, void* in, size_t len);
  static void CreateConnectionCallback(lws_sorted_usec_list_t* sul);
  // Create the lws context if it doesn't exists, increment the ref count by 1
  static bool IncRefCount();
  static void DecRefCount();

  static struct lws_context* lws_context_;
  static struct lws_protocols lws_protocols_[2];
  static std::thread message_loop_;
  static std::mutex context_mutex_;
  static int ref_count_;
  static std::map<void*, std::weak_ptr<WsConnection>> weak_by_ptr_;
  static std::mutex map_mutex_;

  WsConnection(int port, const std::string& addr, const std::string& path,
               Security secure);

  void OnError(const std::string& error);
  void OnReceive(const uint8_t* data, size_t len, bool is_binary);
  void OnOpen();
  void OnClose();
  void OnWriteable();

  ExtendedSul extended_sul_;
  struct lws* wsi_;
  const int port_;
  const std::string addr_;
  const std::string path_;
  const Security security_;

  std::weak_ptr<WsConnectionObserver> observer_;

  // each element contains the data to be sent and whether it's binary or not
  std::deque<WsBuffer> write_queue_;
  std::mutex write_queue_mutex_;
};
