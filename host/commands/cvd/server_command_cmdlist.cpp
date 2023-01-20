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

#include "host/commands/cvd/server_command_cmdlist.h"

#include <json/json.h>
#include <mutex>
#include <unordered_set>

#include <android-base/strings.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/utils/contains.h"
#include "common/libs/utils/result.h"
#include "common/libs/utils/subprocess.h"
#include "cvd_server.pb.h"
#include "host/commands/cvd/server.h"
#include "host/commands/cvd/server_client.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

class CvdListcmdCommandHandler : public CvdServerHandler, public LateInjected {
 public:
  INJECT(CvdListcmdCommandHandler(
      cvd_cmd_impl::SubprocessWaiter& subprocess_waiter))
      : subprocess_waiter_{subprocess_waiter} {}

  Result<bool> CanHandle(const RequestWithStdio& request) const {
    const auto& args = request.Message().command_request().args();
    if (args.size() < 2) {
      return false;
    }
    return Contains(CmdList(), args[1]);
  }

  /**
   * Returns the list of valid subcommands that cvd server can handle.
   *
   * The server is in the best position to list all the subcommands. This list
   * is, however, needed by the parser. For now, the parser is in the client
   * side, and is planned to be moved to the server side eventually. Until it
   * is done, we offer an undocumented (not present in the help message) subcmd
   * that is "subcmd-list."  This is the implementation.
   *
   * TODO(kwstephenkim): move the argument separator parser from the client to
   * the server side, and delete this function.
   *
   */
  Result<cvd::Response> Handle(const RequestWithStdio& request) override {
    std::unique_lock interrupt_lock(interruptible_);
    CF_EXPECT(!interrupted_, "Interrupted");
    CF_EXPECT(CanHandle(request));
    std::unordered_set<std::string> subcmds;
    for (const auto& handler : server_handlers_) {
      auto&& cmds_list = handler->CmdList();
      for (const auto& cmd : cmds_list) {
        subcmds.insert(cmd);
      }
    }
    CF_EXPECT(!subcmds.empty());

    cvd::Response response;
    response.mutable_command_response();
    response.mutable_status()->set_code(cvd::Status::OK);

    // duplication removed
    std::vector<std::string> subcmds_vec{subcmds.begin(), subcmds.end()};
    const auto subcmds_str = android::base::Join(subcmds_vec, ",");
    Json::Value subcmd_info;
    subcmd_info["subcmd"] = subcmds_str;
    WriteAll(request.Out(), subcmd_info.toStyledString());

    return response;
  }

  Result<void> Interrupt() override {
    std::scoped_lock interrupt_lock(interruptible_);
    interrupted_ = true;
    CF_EXPECT(subprocess_waiter_.Interrupt());
    return {};
  }

  cvd_common::Args CmdList() const override {
    return cvd_common::Args{"cmd-list"};
  }

  Result<void> LateInject(fruit::Injector<>& injector) override {
    server_handlers_ = injector.getMultibindings<CvdServerHandler>();
    return {};
  }

 private:
  std::vector<CvdServerHandler*> server_handlers_;
  cvd_cmd_impl::SubprocessWaiter& subprocess_waiter_;
  std::mutex interruptible_;
  bool interrupted_ = false;
};

fruit::Component<> CvdListcmdComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, CvdListcmdCommandHandler>()
      .addMultibinding<LateInjected, CvdListcmdCommandHandler>();
}

}  // namespace cuttlefish
