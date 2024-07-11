/*
 * Copyright (C) 2024 The Android Open Source Project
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

#include <sys/socket.h>
#include <sys/un.h>

#include <iostream>

#include <absl/status/status.h>
#include <absl/status/statusor.h>

#include "absl/strings/numbers.h"
#include "proxy_common.h"

using absl::ErrnoToStatusCode;
using absl::Status;
using absl::StatusCode;
using absl::StatusOr;

namespace cuttlefish {
namespace process_sandboxer {
namespace {

template <typename T>
T UnwrapStatusOr(StatusOr<T> status_or) {
  if (!status_or.ok()) {
    std::cerr << status_or.status().ToString() << '\n';
    abort();
  }
  return std::move(*status_or);
}

template <typename T>
StatusOr<T> AtoiOr(std::string_view str) {
  T out;
  if (!absl::SimpleAtoi(str, &out)) {
    return Status(StatusCode::kInvalidArgument, "Not an integer");
  }
  return out;
}

StatusOr<int> OpenSandboxManagerSocket() {
  int sock = socket(AF_UNIX, SOCK_SEQPACKET, 0);
  if (sock < 0) {
    return Status(ErrnoToStatusCode(errno), "`socket` failed");
  }

  sockaddr_un addr = sockaddr_un{
      .sun_family = AF_UNIX,
  };
  auto size = std::min(sizeof(addr.sun_path), kManagerSocketPath.size());
  strncpy(addr.sun_path, kManagerSocketPath.data(), size);

  if (connect(sock, (sockaddr*)&addr, sizeof(addr)) < 0) {
    return Status(ErrnoToStatusCode(errno), "`connect` failed");
  }

  return sock;
}

int ProcessSandboxerMain(int argc, char** argv) {
  int sock = UnwrapStatusOr(OpenSandboxManagerSocket());
  UnwrapStatusOr(SendStringMsg(sock, "begin argv"));
  UnwrapStatusOr(SendStringMsg(sock, std::to_string(argc)));
  for (auto i = 0; i < argc; i++) {
    UnwrapStatusOr(SendStringMsg(sock, argv[i]));
  }
  UnwrapStatusOr(SendStringMsg(sock, "end argv"));

  // If signals other than SIGKILL become relevant, this should `poll` to check
  // both `sock` and a `signalfd`.
  while (true) {
    auto command = UnwrapStatusOr(Message::RecvFrom(sock));
    if (command.Data() == "exit") {
      auto message = UnwrapStatusOr(Message::RecvFrom(sock));
      return UnwrapStatusOr(AtoiOr<int>(message.Data()));
    }
    std::cerr << "Unexpected message: '" << command.Data() << "'\n";
    return 1;
  }

  return 0;
}

}  // namespace
}  // namespace process_sandboxer
}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::process_sandboxer::ProcessSandboxerMain(argc, argv);
}
