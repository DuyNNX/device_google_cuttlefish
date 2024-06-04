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

#include "VehicleServer.grpc.pb.h"
#include "VehicleServer.pb.h"

#include <android-base/logging.h>
#include <grpc++/grpc++.h>

using ::android::hardware::automotive::vehicle::proto::DumpOptions;
using ::android::hardware::automotive::vehicle::proto::DumpResult;
using ::android::hardware::automotive::vehicle::proto::VehicleServer;
using ::grpc::ClientContext;
using ::grpc::CreateChannel;
using ::grpc::InsecureChannelCredentials;
using ::grpc::Status;

// A GRPC server for VHAL running on the guest Android.
// argv[1]: Config directory path containing property config file (e.g.
// DefaultProperties.json).
// argv[2]: The vsock port number used by this server.
int main(int argc, char* argv[]) {
  unsigned int ethPort;
  int argIndex;
  for (argIndex = 1; argIndex < argc; argIndex++) {
    if (strcmp(argv[argIndex], "-port") == 0) {
      CHECK(argIndex + 1 < argc) << "port not specified";
      int port = atoi(argv[argIndex + 1]);
      CHECK(port != 0) << "Invalid port specified: " << argv[argIndex + 1];
      ethPort = static_cast<unsigned int>(port);
      argIndex++;
      continue;
    }
    break;
  }

  CHECK(ethPort != 0) << "port not specified, must specify \"-port\"";

  DumpOptions dumpOptions;
  // The rest of the arguments are commands passed to VHAL.
  for (int i = argIndex; i < argc; i++) {
    dumpOptions.add_options(argv[i]);
  }

  std::stringstream ss;
  ss << "localhost:" << ethPort;
  std::string ethAddr = ss.str();

  auto channel = CreateChannel(ethAddr, InsecureChannelCredentials());
  auto stub = VehicleServer::NewStub(channel);
  ClientContext context;
  DumpResult result;
  auto status = stub->Dump(&context, dumpOptions, &result);
  CHECK(status.ok()) << "Failed to call Dump on VHAL proxy server, error: "
                     << status.error_message();

  std::cout << "Debug command finished, result: \n" << result.buffer();
  return 0;
}
