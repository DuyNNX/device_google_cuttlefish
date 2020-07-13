/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include "host/libs/allocd/utils.h"

#include <cstdint>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/fs/shared_buf.h"
#include "host/libs/allocd/request.h"

namespace cuttlefish {

constexpr uint16_t kHeaderVersion = 1;

bool SendJsonMsg(SharedFD client_socket, Json::Value& resp) {
  LOG(INFO) << "Sending JSON message";
  Json::FastWriter writer;
  auto resp_str = writer.write(resp);

  std::string header_buff(sizeof(RequestHeader), 0);

  // fill in header
  RequestHeader* header = reinterpret_cast<RequestHeader*>(header_buff.data());
  header->len = resp_str.size();
  header->version = kHeaderVersion;

  auto payload = header_buff + resp_str;

  return SendAll(client_socket, payload);
}

std::optional<Json::Value> RecvJsonMsg(SharedFD client_socket) {
  LOG(INFO) << "Receiving JSON message";
  RequestHeader header;
  client_socket->Recv(&header, sizeof(header), recv_flags);

  // TODO (paulkirth): consider doing something better w/ the version number?
  // It might make sense to dispatch the rest of the server's behavior based
  // on which version is selected
  if (header.version != kHeaderVersion) {
    LOG(WARNING) << "bad request header version: " << header.version;
  }

  std::string payload = RecvAll(client_socket, header.len);

  JsonRequestReader reader;
  return reader.parse(payload);
}

}  // namespace cuttlefish
