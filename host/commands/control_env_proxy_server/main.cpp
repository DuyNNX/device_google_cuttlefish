/*
 *
 * Copyright 2015 gRPC authors.
 * Copyright (C) 2023 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *     http://www.apache.org/licenses/LICENSE-2.0
 *
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 *
 */

#include <iostream>
#include <memory>
#include <string>

#include <gflags/gflags.h>
#include <grpcpp/ext/proto_server_reflection_plugin.h>
#include <grpcpp/grpcpp.h>
#include <grpcpp/health_check_service_interface.h>

#include "common/libs/utils/result.h"
#include "control_env_proxy.grpc.pb.h"
#include "host/libs/control_env/grpc_service_handler.h"

using controlenvproxyserver::ControlEnvProxyReply;
using controlenvproxyserver::ControlEnvProxyRequest;
using controlenvproxyserver::ControlEnvProxyService;
using google::protobuf::RepeatedPtrField;
using grpc::Server;
using grpc::ServerBuilder;
using grpc::ServerContext;
using grpc::Status;
using grpc::StatusCode;

DEFINE_string(grpc_uds_path, "", "grpc_uds_path");
DEFINE_string(grpc_socket_path, "", "The path of gRPC sockets");

class ControlEnvProxyServiceImpl final
    : public ControlEnvProxyService::Service {
 public:
  Status ControlEnvProxy(ServerContext* context,
                         const ControlEnvProxyRequest* request,
                         ControlEnvProxyReply* reply) override {
    auto cmd = request->cmd();
    auto args = ToVector(request->args());
    auto options = ToVector(request->options());

    auto result =
        cuttlefish::HandleCmds(FLAGS_grpc_socket_path, cmd, args, options);

    if (!TypeIsSuccess(result)) {
      return Status(
          StatusCode::FAILED_PRECONDITION,
          "gRPC call failed. Please check command, arguments and options.");
    }

    reply->set_grpc_reply(*result);

    return Status::OK;
  }

 private:
  template <typename T>
  std::vector<T> ToVector(const RepeatedPtrField<T>& repeated_field) {
    std::vector<T> vec;
    for (const auto& value : repeated_field) {
      vec.push_back(value);
    }
    return vec;
  }
};

void RunServer() {
  std::string server_address("unix:" + FLAGS_grpc_uds_path);
  ControlEnvProxyServiceImpl service;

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