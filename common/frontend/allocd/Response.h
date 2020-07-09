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

#include <cstdint>
#include <string>

#include "Request.h"

namespace cuttlefish {
using ResponseType = RequestType;

struct Response : public Request {
  RequestStatus Status = RequestStatus::None;
  Response() : Request(), Status(RequestStatus::None) {}

  Response(RequestType ty, uint16_t size, RequestStatus st)
      : Request(ty, size), Status(st) {}
};

struct IDResponse : public Response {
  uint32_t ID;
  IDResponse(RequestStatus st, uint32_t id)
      : Response(RequestType::ID, sizeof(ID), st), ID(id) {}
};

struct CreateInterfaceResponse : public Response {
  char InterfaceName[kMaxPayloadSize] = {0};
  CreateInterfaceResponse(RequestStatus st, std::string ifaceName)
      : Response(RequestType::CreateInterface, ifaceName.size(), st),
        InterfaceName{0} {
    ifaceName.copy(InterfaceName, kMaxPayloadSize);
  }
};

struct DestroyInterfaceResponse : public Response {
  DestroyInterfaceResponse(RequestStatus st)
      : Response(RequestType::DestroyInterface, 0, st) {}
};

struct ShutdownResponse : public Response {
  ShutdownResponse(RequestStatus st) : Response(RequestType::Shutdown, 0, st) {}
};

}  // namespace cuttlefish
