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

#include "webrtc/ws_connection.h"

#include "android-base/logging.h"
#include "libwebsockets.h"

namespace {
static constexpr char kProtocolName[] = "lws-websocket-protocol";
static constexpr int kBufferSize = 65536;

static const uint32_t backoff_ms[] = {1000, 2000, 3000, 4000, 5000};

static const lws_retry_bo_t retry = {
    .retry_ms_table = backoff_ms,
    .retry_ms_table_count = LWS_ARRAY_SIZE(backoff_ms),
    .conceal_count = LWS_ARRAY_SIZE(backoff_ms),

    .secs_since_valid_ping = 3,    /* force PINGs after secs idle */
    .secs_since_valid_hangup = 10, /* hangup after secs idle */

    .jitter_percent = 20,
};

}  // namespace

struct lws_context* WsConnection::lws_context_ = nullptr;
struct lws_protocols WsConnection::lws_protocols_[] = {
    {kProtocolName, WsConnection::LwsCallback, 0, kBufferSize, 0, NULL, 0},
    {NULL, NULL, 0, 0, 0, NULL, 0}};
std::thread WsConnection::message_loop_;
std::mutex WsConnection::context_mutex_;
int WsConnection::ref_count_ = 0;
std::map<void*, std::weak_ptr<WsConnection>> WsConnection::weak_by_ptr_;
std::mutex WsConnection::map_mutex_;

std::shared_ptr<WsConnection> WsConnection::Create(int port,
                                                   const std::string& addr,
                                                   const std::string& path,
                                                   Security security) {
  if (!IncRefCount()) {
    return nullptr;
  }
  std::shared_ptr<WsConnection> ret(
      new WsConnection(port, addr, path, security));
  std::weak_ptr<WsConnection> weak_ret(ret);
  ret->extended_sul_.weak_this = weak_ret;
  {
    std::lock_guard<std::mutex> lock(map_mutex_);
    weak_by_ptr_[ret.get()] = weak_ret;
  }

  return ret;
}

WsConnection::WsConnection(int port, const std::string& addr,
                           const std::string& path, Security security)
    : port_(port),
      addr_(addr),
      path_(path),
      security_(security),
      on_open_([]() {}),
      on_close_([]() {}),
      on_error_([](const std::string& error) {
        LOG(ERROR) << "Error detected on websocket: " << error;
      }),
      on_receive_([](const uint8_t*, size_t len, bool) {
        LOG(WARNING) << "Received and ignored " << len
                     << " bytes over websocket";
      }) {}

WsConnection::~WsConnection() {
  {
    std::lock_guard<std::mutex> lock(map_mutex_);
    weak_by_ptr_.erase(this);
  }
  WsConnection::DecRefCount();
}

void WsConnection::on_open(OpenCb cb) { on_open_ = cb; }

void WsConnection::on_error(ErrorCb cb) { on_error_ = cb; }

void WsConnection::on_close(CloseCb cb) { on_close_ = cb; }

void WsConnection::on_receive(ReceiveCb cb) { on_receive_ = cb; }

void WsConnection::Connect() {
  lws_sul_schedule(lws_context_, 0, &extended_sul_.sul,
                   WsConnection::CreateConnectionCallback, 1);
}

void WsConnection::OnError(const std::string& error) { on_error_(error); }
void WsConnection::OnReceive(const uint8_t* data, size_t len, bool is_binary) {
  on_receive_(data, len, is_binary);
}
void WsConnection::OnOpen() { on_open_(); }
void WsConnection::OnClose() { on_close_(); }

void WsConnection::OnWriteable() {
  WsBuffer buffer;
  {
    std::lock_guard<std::mutex> lock(write_queue_mutex_);
    if (write_queue_.size() == 0) {
      return;
    }
    buffer = std::move(write_queue_.front());
    write_queue_.pop_front();
  }
  auto flags = lws_write_ws_flags(
      buffer.is_binary() ? LWS_WRITE_BINARY : LWS_WRITE_TEXT, true, true);
  auto res = lws_write(wsi_, buffer.data(), buffer.size(),
                       (enum lws_write_protocol)flags);
  if (res != buffer.size()) {
    LOG(WARNING) << "Unable to send the entire message!";
  }
}

bool WsConnection::Send(const uint8_t* data, size_t len, bool binary) {
  if (!wsi_) {
    LOG(WARNING) << "Send called on an uninitialized connection!!";
    return false;
  }
  WsBuffer buffer(data, len, binary);
  {
    std::lock_guard<std::mutex> lock(write_queue_mutex_);
    write_queue_.emplace_back(std::move(buffer));
  }

  lws_callback_on_writable(wsi_);
  return true;
}

int WsConnection::LwsCallback(struct lws* wsi, enum lws_callback_reasons reason,
                              void* user, void* in, size_t len) {
  std::shared_ptr<WsConnection> connection;
  {
    std::lock_guard<std::mutex> lock(map_mutex_);
    if (weak_by_ptr_.count(user) == 0) {
      return 0;
    }
    connection = weak_by_ptr_[user].lock();
    if (!connection) {
      return 0;
    }
  }
  switch (reason) {
    case LWS_CALLBACK_CLIENT_CONNECTION_ERROR:
      connection->OnError(in ? (char*)in : "(null)");
      break;

    case LWS_CALLBACK_CLIENT_RECEIVE:
      connection->OnReceive((const uint8_t*)in, len, lws_frame_is_binary(wsi));
      break;

    case LWS_CALLBACK_CLIENT_ESTABLISHED:
      connection->OnOpen();
      break;

    case LWS_CALLBACK_CLIENT_CLOSED:
      connection->OnClose();
      break;

    case LWS_CALLBACK_CLIENT_WRITEABLE:
      connection->OnWriteable();
      break;

    default:
      LOG(VERBOSE) << "Unhandled value: " << reason;
      return lws_callback_http_dummy(wsi, reason, user, in, len);
  }

  return 0;
}
void WsConnection::CreateConnectionCallback(lws_sorted_usec_list_t* sul) {
  std::shared_ptr<WsConnection> connection =
      reinterpret_cast<ExtendedSul*>(sul)->weak_this.lock();
  if (!connection) {
    LOG(WARNING) << "The object was already destroyed by the time of the first "
                 << "connection attempt. That's unusual.";
    return;
  }
  struct lws_client_connect_info connect_info;

  memset(&connect_info, 0, sizeof(connect_info));

  connect_info.context = lws_context_;
  connect_info.port = connection->port();
  connect_info.address = connection->address().c_str();
  connect_info.path = connection->path().c_str();
  connect_info.host = connect_info.address;
  connect_info.origin = connect_info.address;
  switch (connection->security()) {
    case Security::kAllowSelfSigned:
      connect_info.ssl_connection = LCCSCF_ALLOW_SELFSIGNED |
                                    LCCSCF_SKIP_SERVER_CERT_HOSTNAME_CHECK |
                                    LCCSCF_USE_SSL;
      break;
    case Security::kStrict:
      connect_info.ssl_connection = LCCSCF_USE_SSL;
      break;
    case Security::kInsecure:
      connect_info.ssl_connection = 0;
      break;
  }
  connect_info.protocol = "UNNUSED";
  connect_info.local_protocol_name = kProtocolName;
  connect_info.pwsi = &connection->wsi_;
  connect_info.retry_and_idle_policy = &retry;
  connect_info.userdata = connection.get();

  if (!lws_client_connect_via_info(&connect_info)) {
    LOG(ERROR) << "Connection failed!";
  }
}
bool WsConnection::IncRefCount() {
  std::lock_guard<std::mutex> lock(context_mutex_);
  if (ref_count_ == 0) {
    // Create the context
    struct lws_context_creation_info context_info = {};
    context_info.port = CONTEXT_PORT_NO_LISTEN;
    context_info.options = LWS_SERVER_OPTION_DO_SSL_GLOBAL_INIT;
    context_info.protocols = lws_protocols_;
    lws_context_ = lws_create_context(&context_info);
    if (!lws_context_) {
      LOG(ERROR) << "lws context creation failed";
      return false;
    }
    message_loop_ = std::thread([]() {
      while (true) lws_service(lws_context_, 0);
    });
  }
  ++ref_count_;
  return true;
}
void WsConnection::DecRefCount() {
  if (--ref_count_ == 0) {
    lws_context_destroy(lws_context_);
  }
}
