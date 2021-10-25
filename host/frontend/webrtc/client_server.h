//
// Copyright (C) 2021 The Android Open Source Project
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
// limitations under the License.

#pragma once

#include <atomic>
#include <memory>
#include <string>
#include <thread>

#include <libwebsockets.h>

namespace cuttlefish {
// Utility class to serve the client files in a thread
class ClientFilesServer {
 public:
  ClientFilesServer(const std::string& dir);
  // The server must be destroyed from the same thread where StartServer was
  // called otherwise a race may occur if it's destroyed immediately after
  // started.
  ~ClientFilesServer();
  // Creates server context and binds to the port. Returns the port number.
  int Initialize();
  // Starts the http server in a new thread
  void StartServer();

 private:
  std::string dir_;
  lws_http_mount mount_;
  lws_context_creation_info info_;
  lws_context* context_ = nullptr;
  std::thread server_thread_;
  std::atomic<bool> running_ = false;
};
}  // namespace cuttlefish
