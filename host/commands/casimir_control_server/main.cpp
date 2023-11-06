/*
 * Copyright 2023 The Android Open Source Project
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

#include <iostream>
#include <memory>
#include <string>

#include <gflags/gflags.h>
#include <grpcpp/ext/proto_server_reflection_plugin.h>
#include <grpcpp/grpcpp.h>
#include <grpcpp/health_check_service_interface.h>

#include "casimir_control.grpc.pb.h"
#include "casimir_controller.h"

using casimircontrolserver::CasimirControlService;
using casimircontrolserver::SendApduReply;
using casimircontrolserver::SendApduRequest;

using cuttlefish::CasimirController;

using google::protobuf::Empty;
using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::Status;
using grpc::StatusCode;
using std::string;
using std::vector;

DEFINE_string(grpc_uds_path, "", "grpc_uds_path");
DEFINE_int32(casimir_rf_port, -1, "RF port to control Casimir");

class CasimirControlServiceImpl final : public CasimirControlService::Service {
  Status SendApdu(ServerContext* context, const SendApduRequest* request,
                  SendApduReply* response) override {
    response->clear_response();

    CasimirController device;
    auto init_res = device.Init(FLAGS_casimir_rf_port);
    if (!init_res.ok()) {
      LOG(ERROR) << "Failed to initialize connection to casimir: "
                 << init_res.error().Trace();
      return Status(StatusCode::FAILED_PRECONDITION,
                    "Failed to connect with casimir");
    }

    auto poll_res = device.Poll();
    if (!poll_res.ok()) {
      LOG(ERROR) << "Failed to poll(): " << poll_res.error().Trace();
      return Status(StatusCode::FAILED_PRECONDITION,
                    "Failed to poll and select NFC-A and ISO-DEP");
    }
    uint16_t id = poll_res.value();

    auto apdu = std::make_shared<vector<uint8_t>>(request->apdu().begin(),
                                                  request->apdu().end());
    auto send_res = device.SendApdu(id, apdu);
    if (!send_res.ok()) {
      LOG(ERROR) << "Failed to send APDU bytes: " << send_res.error().Trace();
      return Status(StatusCode::UNKNOWN, "Failed to send bytes");
    }
    response->set_response(
        string(send_res.value()->begin(), send_res.value()->end()));
    // Returns OK althought returned bytes is valids if ends with [0x90, 0x00].
    return Status::OK;
  }
};

void RunServer() {
  std::string server_address("unix:" + FLAGS_grpc_uds_path);
  CasimirControlServiceImpl service;

  grpc::EnableDefaultHealthCheckService(true);
  grpc::reflection::InitProtoReflectionServerBuilderPlugin();
  ServerBuilder builder;
  // Listen on the given address without any authentication mechanism.
  builder.AddListeningPort(server_address, grpc::InsecureServerCredentials());
  // Register "service" as the instance through which we'll communicate with
  // clients. In this case it corresponds to an *synchronous* service.
  builder.RegisterService(&service);
  // Finally assemble the server.
  std::unique_ptr<Server> server(builder.BuildAndStart());
  std::cout << "Server listening on " << server_address << std::endl;

  // Wait for the server to shutdown. Note that some other thread must be
  // responsible for shutting down the server for this call to ever return.
  server->Wait();
}

int main(int argc, char** argv) {
  ::gflags::ParseCommandLineFlags(&argc, &argv, true);
  RunServer();

  return 0;
}
