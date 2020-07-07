/*
 * Copyright (C) 2018 The Android Open Source Project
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
#include <cstdint>
#include <set>

#include "alloc_utils.h"
#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

/* Manages static resources while the daemon is running
 * It validates incoming requests, and provides a response
 *
 *
 */
struct ResourceManager {
 private:
  std::atomic_uint32_t GlobalID = 0;
  std::set<std::string> ActiveInterfaces;
  cuttlefish::SharedFD ShutdownSocket;
  std::string location = defaultLocation;
  bool use_json = false;

 public:
  ResourceManager() = default;

  ~ResourceManager();

  void SetSocketLocation(std::string sock_name);

  //void Server();

  void JsonServer();

 private:
  uint32_t AllocateID();

  bool AddInterface(std::string iface);

  bool RemoveInterface(std::string iface);

  bool ValidateRequest(Json::Value& request);

  std::string RecvAll(cuttlefish::SharedFD sock, const size_t count);

  //void HandleIdRequest(SharedFD client_socket);

  //void HandleShutdownRequest(SharedFD client_socket);

  //void HandleCreateInterfaceRequest(SharedFD client_socket);

  //void HandleDestroyInterfaceRequest(SharedFD client_socket, size_t len);

  //void SendCreateInterfaceResponse(SharedFD client_socket, bool success,
                                   //std::string iface);

  void JsonHandleIdRequest(SharedFD client_socket);

  void JsonHandleShutdownRequest(SharedFD client_socket);

  void JsonHandleCreateInterfaceRequest(SharedFD client_socket,
                                        Json::Value& request);

  void JsonHandleDestroyInterfaceRequest(SharedFD client_socket,
                                         Json::Value& request);

  bool CheckCredentials(SharedFD client_socket, uid_t uid);
};
}  // namespace cuttlefish
