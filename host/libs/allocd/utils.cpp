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

#include "utils.h"

namespace cuttlefish {
bool SendAll(SharedFD sock, const std::string& msg) {
  // from adb_connection_maintainer.cpp
  ssize_t total_written{};
  while (total_written < static_cast<ssize_t>(msg.size())) {
    if (!sock->IsOpen()) {
      return false;
    }
    auto just_written = sock->Send(msg.c_str() + total_written,
                                   msg.size() - total_written, MSG_NOSIGNAL);
    if (just_written <= 0) {
      return false;
    }
    total_written += just_written;
  }
  return true;
}

std::string RecvAll(SharedFD sock, const size_t count) {
  // from adb_connection_maintainer.cpp
  size_t total_read{};
  std::unique_ptr<char[]> data(new char[count]);
  while (total_read < count) {
    auto just_read = sock->Read(data.get() + total_read, count - total_read);
    if (just_read <= 0) {
      LOG(WARNING) << "socket closed early";
      return {};
    }
    total_read += just_read;
  }
  return {data.get(), count};
}

bool SendJsonMsg(SharedFD client_socket, Json::Value& resp) {
  LOG(INFO) << "Sending response to client";
  Json::FastWriter writer;
  auto resp_str = writer.write(resp);

  std::string header_buff(sizeof(RequestHeader), 0);

  // fill in header
  RequestHeader* header = reinterpret_cast<RequestHeader*>(header_buff.data());
  header->len = resp_str.size();
  header->version = 1;

  auto payload = header_buff + resp_str;

  // client_socket->Send(header_buff.get(), len, send_flags);
  return SendAll(client_socket, payload);
}

std::optional<Json::Value> RecvJsonMsg(SharedFD client_socket) {
  RequestHeader header;
  // char recv_buff[kMaxPayloadSize] = { 0 };:e
  client_socket->Recv(&header, sizeof(header), recv_flags);

  // consider doing something better w/ the version number?
  // It might make sense to dispatch the rest of the server's behavior based
  // on which version is selected
  if (header.version != 1) {
    LOG(WARNING) << "bad request header version: " << header.version;
  }

  std::string payload = RecvAll(client_socket, header.len);

  JsonRequestReader reader;
  return reader.parse(payload);
}

std::string ReqTyToStr(RequestType req_ty) {
  switch (req_ty) {
    case RequestType::ID:
      return "alloc_id";

    case RequestType::Shutdown:
      return "shutdown";

    case RequestType::CreateInterface:
      return "create_interface";

    case RequestType::DestroyInterface:
      return "destroy_interface";

    case RequestType::None:
      return "none ";

    case RequestType::Invalid:
      return "invalid";
  }
}

RequestType StrToReqTy(std::string req) {
  if (req == "none") return RequestType::None;
  if (req == "alloc_id") return RequestType::ID;
  if (req == "create_interface") return RequestType::CreateInterface;
  if (req == "destroy_interface") return RequestType::DestroyInterface;
  if (req == "shutdown") return RequestType::Shutdown;
  if (req == "shutdown") return RequestType::Shutdown;

  return RequestType::Invalid;
}

std::string StatusToStr(RequestStatus st) {
  switch (st) {
    case RequestStatus::None:
      return "none";
    case RequestStatus::Success:
      return "success";
    case RequestStatus::Failure:
      return "failure";
  }
}

std::string IfaceTyToStr(IfaceType iface) {
  switch (iface) {
    case IfaceType::Invalid:
      return "invalid";
    case IfaceType::mtap:
      return "mtap";
    case IfaceType::wtap:
      return "wtap";
    case IfaceType::wbr:
      return "wbr";
  }
}

IfaceType StrToIfaceTy(std::string iface) {
  if (iface == "mtap") return IfaceType::mtap;
  if (iface == "wtap") return IfaceType::wtap;
  if (iface == "wbr") return IfaceType::wbr;

  return IfaceType::Invalid;
}

}  // namespace cuttlefish
