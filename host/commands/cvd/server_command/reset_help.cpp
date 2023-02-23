/*
 * Copyright (C) 2023 The Android Open Source Project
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

#include "host/commands/cvd/server_command/reset_help.h"

#include <sys/types.h>

#include <mutex>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/contains.h"
#include "common/libs/utils/result.h"
#include "host/commands/cvd/server_command/server_handler.h"
#include "host/commands/cvd/server_command/utils.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

/**
 * For cvd help reset.
 *
 * cvd reset <options> should be caught by the client. cvd help reset
 * will reach the server, and the server will try to handle
 * "cvd reset --help"
 *
 * At the time, the given commands might have been:
 *   cvd help reset <some other flags>
 *
 * The server will change that to "cvd reset --help <some other flags>"
 *
 * However, in any case, cvd reset handler on the server side should
 * lead the user to try "cvd reset --help"
 */
class CvdResetCommandHandler : public CvdServerHandler {
 public:
  INJECT(CvdResetCommandHandler()) {}

  Result<bool> CanHandle(const RequestWithStdio& request) const {
    auto invocation = ParseInvocation(request.Message());
    return invocation.command == kResetSubcmd;
  }

  Result<cvd::Response> Handle(const RequestWithStdio& request) override;
  Result<void> Interrupt() override {
    // subprocess_wait_ is appropriate when the handler fork-and-exec
    // another commands that may take a long time. Reset handler only
    // writes help messages.
    std::scoped_lock interrupt_lock(interruptible_);
    interrupted_ = true;
    return {};
  }
  cvd_common::Args CmdList() const override { return {kResetSubcmd}; }

 private:
  Result<cvd::Status> ResetHelp(const SharedFD& out) const;

  std::mutex interruptible_;
  bool interrupted_ = false;
  static constexpr char kResetSubcmd[] = "reset";
};

Result<cvd::Response> CvdResetCommandHandler::Handle(
    const RequestWithStdio& request) {
  std::unique_lock interrupt_lock(interruptible_);
  CF_EXPECT(!interrupted_, "Interrupted");
  CF_EXPECT(CanHandle(request));
  CF_EXPECT(request.Credentials() != std::nullopt);

  cvd::Response response;
  response.mutable_command_response();

  auto [sub_cmd, args] = ParseInvocation(request.Message());
  *response.mutable_status() = CF_EXPECT(ResetHelp(request.Out()));
  return response;
}

Result<cvd::Status> CvdResetCommandHandler::ResetHelp(
    const SharedFD& out) const {
  CF_EXPECT_NE(WriteAll(out, "cvd reset <options>\n"), -1);
  CF_EXPECT_NE(WriteAll(out, "  e.g. cvd reset --help\n"), -1);
  CF_EXPECT_NE(WriteAll(out, "\n"), -1);
  CF_EXPECT_NE(
      WriteAll(out, "* \"cvd reset\" is purely supported by the cvd client\n"),
      -1);
  cvd::Status status;
  status.set_code(cvd::Status::OK);
  return status;
}

fruit::Component<> CvdResetCommandComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, CvdResetCommandHandler>();
}

}  // namespace cuttlefish
