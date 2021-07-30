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

#include <future>
#include <thread>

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
  CvdServerImpl(std::promise<bool> shutdown) : shutdown_(std::move(shutdown)) {}

  grpc::Status GetVersion(grpc::ServerContext* context,
                          const cuttlefish::cvd::VersionRequest* /*request*/,
                          cuttlefish::cvd::VersionResponse* response) override {
    response->set_major(cvd::kVersionMajor);
    response->set_minor(cvd::kVersionMinor);
    return grpc::Status::OK;
  }

  grpc::Status Shutdown(
      grpc::ServerContext* context,
      const cuttlefish::cvd::ShutdownRequest* /*request*/,
      cuttlefish::cvd::ShutdownResponse* /*response*/) override {
    shutdown_.set_value(true);
    return grpc::Status::OK;
  }

  grpc::Status HandleCommand(
      grpc::ServerContext* context,
      const cuttlefish::cvd::CommandRequest* request,
      cuttlefish::cvd::CommandResponse* /*response*/) override {
    std::cout << request->command() << std::endl;
    std::cout << request->host_tool_directory() << std::endl;
    return grpc::Status::OK;
  }

 private:
  std::promise<bool> shutdown_;
};

int CvdServerMain(int argc, char** argv) {
  android::base::InitLogging(argv, android::base::StderrLogger);

  // https://grpc.io/docs/languages/cpp/basics/

  std::promise<bool> shutdown_promise;
  std::future<bool> shutdown_future = shutdown_promise.get_future();
  CvdServerImpl service(std::move(shutdown_promise));

  grpc::ServerBuilder builder;
  builder.AddListeningPort(cvd::kServerPath, grpc::InsecureServerCredentials());
  builder.RegisterService(&service);
  std::unique_ptr<grpc::Server> server(builder.BuildAndStart());

  std::thread wait_loop([&server]() {
    std::cout << "Server listening on " << cvd::kServerPath << std::endl;
    server->Wait();
  });
  shutdown_future.wait();
  server->Shutdown();
  wait_loop.join();

  return 0;
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  return cuttlefish::CvdServerMain(argc, argv);
}
