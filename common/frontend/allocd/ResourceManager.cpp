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

#include "ResourceManager.h"

#include <android-base/logging.h>
#include <pwd.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <cstdint>
#include <cstdlib>
#include <iomanip>
#include <memory>
#include <sstream>

#include "Request.h"
#include "Response.h"
#include "alloc_utils.h"
#include "common/libs/fs/shared_fd.h"
#include "json/writer.h"
#include "utils.h"

using namespace cuttlefish;

ResourceManager::~ResourceManager() {
  bool success = true;
  for (auto it = ActiveInterfaces.begin(); it != ActiveInterfaces.end();) {
    success &= destroy_tap(*it);
    it = ActiveInterfaces.erase(it);
  }

  if (!use_json) {
    ShutdownResponse response(success ? RequestStatus::Success
                                      : RequestStatus::Failure);
    ShutdownSocket->Send(&response, sizeof(ShutdownResponse), 0);
  } else {
    Json::Value resp;
    resp["request_type"] = "shutdown";
    resp["request_status"] = success ? "success" : "failure";
    SendJsonMsg(ShutdownSocket, resp);
  }
  LOG(INFO) << "Daemon Shutdown complete";
  unlink(location.c_str());
}

void ResourceManager::SetSocketLocation(std::string sock_name) {
  location = sock_name;
}

uint32_t ResourceManager::AllocateID() {
  return GlobalID.fetch_add(1, std::memory_order_relaxed);
}

bool ResourceManager::AddInterface(std::string iface) {
  bool success = ActiveInterfaces.insert(iface).second;
  if (success) {
    success = create_tap(iface);
  }

  if (!success) LOG(WARNING) << "FAILED TO ADD INTERFACE!";
  return success;
}

bool ResourceManager::RemoveInterface(std::string iface) {
  if (ActiveInterfaces.find(iface) != ActiveInterfaces.end())
    LOG(INFO) << "Interface: '" << iface << " was found";

  bool success = ActiveInterfaces.erase(iface) > 0;
  if (success)
    success |= destroy_tap(iface);
  else
    LOG(INFO) << "Interface: '" << iface << " was not erased";

  return success;
}
void ResourceManager::SendCreateInterfaceResponse(SharedFD client_socket,

                                                  bool success,
                                                  std::string iface) {
  auto status = (success ? RequestStatus::Success : RequestStatus::Failure);
  CreateInterfaceResponse resp(status, iface);
  client_socket->Send(&resp, sizeof(resp), send_flags);
}

bool ResourceManager::ValidateRequest(Json::Value& request) {
  if (!request.isMember("request_type") ||
      !request["request_type"].isString()) {
    LOG(WARNING) << "Input event doesn't have a valid 'request_type' field";
    return false;
  }
  return true;
}
void ResourceManager::Server() {
  LOG(INFO) << "starting server on " << location;
  auto server =
      SharedFD::SocketLocalServer(location, false, SOCK_STREAM, socket_mode);
  CHECK(server->IsOpen()) << "Could not start server at " << location;
  LOG(INFO) << "Accepting client connections";

  while (true) {
    auto client_socket = SharedFD::Accept(*server);
    CHECK(client_socket->IsOpen()) << "error creating client socket";
    Request req;
    // char recv_buff[kMaxPayloadSize] = { 0 };:e
    client_socket->Recv(&req, sizeof(req), recv_flags);

    switch (req.ReqTy) {
      case RequestType::ID: {
        HandleIdRequest(client_socket);
        break;
      }
      case RequestType::Shutdown: {
        HandleShutdownRequest(client_socket);
        return;
      }
      case RequestType::CreateInterface: {
        HandleCreateInterfaceRequest(client_socket);
        break;
      }
      case RequestType::DestroyInterface: {
        HandleDestroyInterfaceRequest(client_socket, req.len);
        break;
      }
      case RequestType::None: {
        break;
      }
      case RequestType::Invalid: {
        LOG(WARNING) << "Invalid Request Type, closing connection";
        break;
      }
    }
    LOG(INFO) << "closing client socket";
    client_socket->Close();
  }
  LOG(INFO) << "closing server socket";
  server->Close();
}

std::string ResourceManager::RecvAll(SharedFD sock, const size_t count) {
  return cuttlefish::RecvAll(sock, count);
}

void ResourceManager::HandleIdRequest(SharedFD client_socket) {
  auto id = AllocateID();
  IDResponse resp(RequestStatus::Success, id);
  client_socket->Send(&resp, sizeof(resp), send_flags);
}

void ResourceManager::JsonServer() {
  use_json = true;
  LOG(INFO) << "starting server on " << defaultLocation;
  auto server = SharedFD::SocketLocalServer(defaultLocation, false, SOCK_STREAM,
                                            socket_mode);
  CHECK(server->IsOpen()) << "Could not start server at " << defaultLocation;
  LOG(INFO) << "Accepting client connections";

  while (true) {
    auto client_socket = SharedFD::Accept(*server);
    CHECK(client_socket->IsOpen()) << "error creating client socket";

    struct timeval timeout;
    timeout.tv_sec = 10;
    timeout.tv_usec = 0;

    int err = client_socket->SetSockOpt(SOL_SOCKET, SO_RCVTIMEO, &timeout,
                                        sizeof(timeout));
    if (err < 0) {
      LOG(WARNING) << "Could not set socket timeout";
      continue;
    }

    auto req_opt = RecvJsonMsg(client_socket);

    if (!req_opt) {
      LOG(WARNING) << "Invalid JSON Request, closing connection";
    }

    Json::Value req = req_opt.value();

    if (!ValidateRequest(req)) {
      continue;
    }

    auto req_ty = StrToReqTy(req["request_type"].asString());

    switch (req_ty) {
      case RequestType::ID: {
        JsonHandleIdRequest(client_socket);
        break;
      }
      case RequestType::Shutdown: {
        JsonHandleShutdownRequest(client_socket);
        return;
      }
      case RequestType::CreateInterface: {
        JsonHandleCreateInterfaceRequest(client_socket, req);
        break;
      }
      case RequestType::DestroyInterface: {
        JsonHandleDestroyInterfaceRequest(client_socket, req);
        break;
      }
      case RequestType::Invalid: {
        LOG(WARNING) << "Invalid Request Type, closing connection";
        break;
      }
      case RequestType::None: {
        break;
      }
    }
    client_socket->Close();
  }
  server->Close();
}

void ResourceManager::HandleShutdownRequest(SharedFD client_socket) {
  LOG(INFO) << "Received Shutdown Request";
  ShutdownSocket = client_socket;
}

void ResourceManager::HandleCreateInterfaceRequest(SharedFD client_socket) {
  LOG(INFO) << "Received CreateInterface Request";
  CreateInterfaceRequest req;
  auto err = client_socket->Recv(&req.uid, sizeof(uid_t) + sizeof(RequestType),
                                 recv_flags);
  if (err < 0) {
    LOG(WARNING) << "could not receive complete request";
    SendCreateInterfaceResponse(client_socket, false, "");
    return;
  }

  // TODO: use result of CheckCredentials()
  if (!CheckCredentials(client_socket, req.uid)) {
    LOG(WARNING) << "Credential check failed";
    SendCreateInterfaceResponse(client_socket, false, "");
    return;
  }

  auto user_opt = getUserName(req.uid);

  bool success = false;
  std::stringstream ss;
  if (!user_opt) {
    LOG(WARNING) << "UserName could not be matched to UID, closing request";
  } else {
    // TODO: ID part of interface can only be 0-99, so maybe track in an
    // array/bitset?
    ss << "cvd-" << IfaceTyToStr(req.iface) << "-"
       << user_opt.value().substr(0, 4) << std::setfill('0') << std::setw(2)
       << AllocateID() % 100;
    success = AddInterface(ss.str());
  }

  SendCreateInterfaceResponse(client_socket, success, ss.str());
}

void ResourceManager::HandleDestroyInterfaceRequest(SharedFD client_socket,
                                                    size_t len) {
  DestroyInterfaceRequest req("");
  client_socket->Recv(&req.InterfaceName,
                      std::min(sizeof(req.InterfaceName), len), recv_flags);

  LOG(INFO) << "Received DestroyInterface Request for " << req.InterfaceName;
  auto success = RemoveInterface(req.InterfaceName);
  DestroyInterfaceResponse resp(success ? RequestStatus::Success
                                        : RequestStatus::Failure);
  client_socket->Send(&resp, sizeof(resp), send_flags);
}

bool ResourceManager::CheckCredentials(SharedFD client_socket, uid_t uid) {
  bool success = true;

  // do nothing code to avoid unused parameters. remove if enabling checks
  if (!uid || !client_socket->IsOpen()) {
    return false;
  }

#if 0
  // TODO: SharedFD could support checking the euid from the socket w/
  // getsockopt, but we would have to add support. This snippet is will work,
  // but I want to avoid changing external code for now, so I've removed the
  // change from lib/fs/shared_fd.h. Add it back, or remove the credential check
  /*
    int GetSockOpt(int level, int optname, void* optval, socklen_t* optlen) {
      errno = 0;
      int rval = getsockopt(fd_, level, optname, optval, optlen);
      errno_ = errno;
      return rval;
    }
  */

  struct ucred ucred {};
  socklen_t len = sizeof(struct ucred);

  // TODO: replace magic number for error code
  if (-1 == client_socket->GetSockOpt(SOL_SOCKET, SO_PEERCRED, &ucred, &len)) {
    LOG(WARNING) << "Failed to get Socket Credentials";
    // TODO: check erno and failure conditions
  }

  if (uid != ucred.uid) {
    LOG(WARNING) << "Message UID: " << uid
                 << " does not match socket's EUID: " << ucred.uid;
    // TODO: do something useful here
    success = false;
  }
#endif

  return success;
}

void ResourceManager::JsonHandleIdRequest(SharedFD client_socket) {
  Json::Value resp;
  resp["request_type"] = "allocate_id";
  resp["request_status"] = "success";
  resp["id"] = AllocateID();
  SendJsonMsg(client_socket, resp);
}

void ResourceManager::JsonHandleShutdownRequest(SharedFD client_socket) {
  // TODO: we need to handle json client shutdown
  LOG(INFO) << "Received Shutdown Request";
  ShutdownSocket = client_socket;
}

void ResourceManager::JsonHandleCreateInterfaceRequest(SharedFD client_socket,
                                                       Json::Value& request) {
  LOG(INFO) << "Received CreateInterface Request";

  if (!request.isMember("uid") || !request["uid"].isUInt()) {
    LOG(WARNING) << "Input event doesn't have a valid 'uid' field";
  }
  if (!request.isMember("iface_type") || !request["iface_type"].isString()) {
    LOG(WARNING) << "Input event doesn't have a valid 'iface_type' field";
  }

  auto uid = request["uid"].asUInt();

  const char* request_type = "request_type";
  Json::Value resp;
  resp[request_type] = "create_interface";
  resp["iface_name"] = "";
  resp["request_status"] = "failure";

  // TODO: use result of CheckCredentials()
  if (!CheckCredentials(client_socket, uid)) {
    LOG(WARNING) << "Credential check failed";
    resp["request_status"] = "failure";
    SendJsonMsg(client_socket, resp);
    return;
  }

  auto user_opt = getUserName(uid);

  bool success = false;
  std::stringstream ss;
  if (!user_opt) {
    LOG(WARNING) << "UserName could not be matched to UID, closing request";
  } else {
    // TODO: ID part of interface can only be 0-99, so maybe track in an
    // array/bitset?
    ss << "cvd-" << request["iface_type"].asString() << "-"
       << user_opt.value().substr(0, 4) << std::setfill('0') << std::setw(2)
       << AllocateID() % 100;
    success = AddInterface(ss.str());
  }

  if (success) {
    resp["request_status"] = "success";
    resp["iface_name"] = ss.str();
  }

  SendJsonMsg(client_socket, resp);
}

void ResourceManager::JsonHandleDestroyInterfaceRequest(SharedFD client_socket,
                                                        Json::Value& request) {
  if (!request.isMember("iface_name") || !request["iface_name"].isString()) {
    LOG(WARNING) << "Input event doesn't have a valid 'iface_name' field";
  }

  LOG(INFO) << "Received DestroyInterface Request for "
            << request["iface_name"].asString();
  Json::Value resp;
  resp["request_type"] = "destroy_interface";
  auto success = RemoveInterface(request["iface_name"].asString());
  resp["request_status"] = (success ? "success" : "failure");
  SendJsonMsg(client_socket, resp);
}
