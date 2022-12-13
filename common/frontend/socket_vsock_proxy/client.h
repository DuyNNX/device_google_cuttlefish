//
// Copyright (C) 2022 The Android Open Source Project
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

#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {

class Client {
 public:
  virtual cuttlefish::SharedFD Start(int& last_failure_reason) = 0;
  virtual ~Client() = default;
};

class TcpClient : public Client {
 public:
  TcpClient(const char* host, int port);
  cuttlefish::SharedFD Start(int& last_failure_reason) override;

 private:
  std::string host_;
  int port_;
};

class VsockClient : public Client {
 public:
  VsockClient(int id, int port);
  cuttlefish::SharedFD Start(int& last_failure_reason) override;

 private:
  int id_;
  int port_;
};

}