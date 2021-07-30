/*
 * Copyright (C) 2021 The Android Open Source Project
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

#include <android-base/logging.h>
#include <grpcpp/grpcpp.h>

#include "cvd_server.grpc.pb.h"
#include "cvd_server.pb.h"
#include "host/commands/cvd/server.h"

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/flag_parser.h"
#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace {

class CvdServerImpl final : public cuttlefish::cvd::CvdServer::Service {
 public:
  CvdServerImpl() {}

  grpc::Status GetVersion(grpc::ServerContext* context,
                          const cuttlefish::cvd::VersionRequest* request,
                          cuttlefish::cvd::VersionResponse* response) override {
    response->set_major(cvd::kVersionMajor);
    response->set_minor(cvd::kVersionMinor);
    return grpc::Status::OK;
  }

  grpc::Status HandleCommand(
      grpc::ServerContext* context,
      const cuttlefish::cvd::CommandRequest* request,
      cuttlefish::cvd::CommandResponse* response) override {
    return grpc::Status::OK;
  }
};

int CvdServerMain(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);

  // https://grpc.io/docs/languages/cpp/basics/
  CvdServerImpl service;

  grpc::ServerBuilder builder;
  builder.AddListeningPort("0.0.0.0:50051", grpc::InsecureServerCredentials());
  builder.RegisterService(&service);

  std::unique_ptr<grpc::Server> server(builder.BuildAndStart());
  std::cout << "Server listening on 0.0.0.0:50051" << std::endl;
  server->Wait();
  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::CvdServerMain(argc, argv);
}
