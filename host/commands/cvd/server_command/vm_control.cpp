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

#include "host/commands/cvd/server_command/vm_control.h"

#include <android-base/strings.h>

#include <mutex>
#include <optional>
#include <string>
#include <unordered_map>
#include <vector>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/utils/contains.h"
#include "common/libs/utils/subprocess.h"
#include "host/commands/cvd/flag.h"
#include "host/commands/cvd/selector/instance_group_record.h"
#include "host/commands/cvd/selector/instance_record.h"
#include "host/commands/cvd/selector/selector_constants.h"
#include "host/commands/cvd/server_command/server_handler.h"
#include "host/commands/cvd/server_command/utils.h"
#include "host/commands/cvd/types.h"

namespace cuttlefish {

static constexpr char kSuspendResume[] =
    R"(Cuttlefish Virtual Device (CVD) CLI.

Suspend/resume the cuttlefish device

usage: cvd [selector flags] suspend/resume [--help]

Common:
  Selector Flags:
    --group_name=<name>       The name of the instance group
    --instance_name=<names>   The comma-separated list of the instance names

  Args:
    --help                    print this message

Crosvm:
  No crosvm-specific arguments at the moment

QEMU:
  No QEMU-specific arguments at the moment

)";

static constexpr char kSnapshot[] =
    R"(Cuttlefish Virtual Device (CVD) CLI.

Take a snapshot of a cuttlefish device or
Create/restore a cuttlefish device from a snapshot

usage: cvd [selector flags] snapshot take/restore <snapshot path> [vm args]
       cvd snapshot take/restore --help

Common:

  Selector Flags:
    --group_name=<name>       The name of the instance group
    --instance_name=<names>   The comma-separated list of the instance names

  Commands:
    take                      Take the snapshot to the <snapshot path>
    restore                   Restore the device from <snapshot path>

  Args:
    --help                    print this message

Crosvm:
  <snapshot path>:
    Path to the snapshot file

QEMU:
  No QEMU-specific vm arguments yet
)";

class CvdVmControlCommandHandler : public CvdServerHandler {
 public:
  INJECT(CvdVmControlCommandHandler(InstanceManager& instance_manager,
                                    SubprocessWaiter& subprocess_waiter))
      : instance_manager_{instance_manager},
        subprocess_waiter_(subprocess_waiter),
        vm_operations_{{"suspend", kSuspendResume},
                       {"resume", kSuspendResume},
                       {"snapshot", kSnapshot}} {}

  Result<bool> CanHandle(const RequestWithStdio& request) const {
    auto invocation = ParseInvocation(request.Message());
    return Contains(vm_operations_, invocation.command);
  }

  Result<cvd::Response> Handle(const RequestWithStdio& request) override {
    std::unique_lock interrupt_lock(interruptible_);
    CF_EXPECT(!interrupted_, "Interrupted");
    CF_EXPECT(CanHandle(request));
    CF_EXPECT(VerifyPrecondition(request));
    const uid_t uid = request.Credentials()->uid;
    cvd_common::Envs envs =
        cvd_common::ConvertToEnvs(request.Message().command_request().env());

    auto [vm_op, subcmd_args] = ParseInvocation(request.Message());
    /*
     * crosvm suspend/resume/snapshot support --help only. Not --helpxml, etc.
     * Not sure with QEMU but let's be consistent with crosvm
     *
     * Otherwise, IsHelpSubcmd() should be used here instead.
     */
    auto help_flag = CvdFlag("help", false);
    cvd_common::Args subcmd_args_copy{subcmd_args};
    auto help_parse_result = help_flag.CalculateFlag(subcmd_args_copy);
    bool is_help = help_parse_result.ok() && (*help_parse_result);

    if (is_help) {
      auto help_response = CF_EXPECT(HandleHelp(request.Err(), vm_op));
      interrupt_lock.unlock();
      return help_response;
    }
    /*
     * TODO(kwstephenkim): Support QEMU
     *
     * We should add a field that indicates the vm type in the instance
     * database. Then, we should check the field here to set/unset is_crosvm.
     */
    const bool is_crosvm = true;
    CF_EXPECT(is_crosvm == true, "QEMU is not yet supported");

    // here are codes for crosvm
    Command command =
        CF_EXPECT(CrosvmCommand(request, uid, vm_op, subcmd_args, envs));
    SubprocessOptions options;
    CF_EXPECT(subprocess_waiter_.Setup(command.Start(options)));
    interrupt_lock.unlock();

    auto infop = CF_EXPECT(subprocess_waiter_.Wait());
    return ResponseFromSiginfo(infop);
  }

  Result<void> Interrupt() override {
    std::scoped_lock interrupt_lock(interruptible_);
    interrupted_ = true;
    CF_EXPECT(subprocess_waiter_.Interrupt());
    return {};
  }
  cvd_common::Args CmdList() const override {
    cvd_common::Args cmd_list;
    cmd_list.reserve(vm_operations_.size());
    for (const auto& [op, _] : vm_operations_) {
      cmd_list.push_back(op);
    }
    return cmd_list;
  }

 private:
  Result<cvd::Response> HandleHelp(const SharedFD& client_stderr,
                                   const std::string& vm_op) {
    CF_EXPECT(Contains(vm_operations_, vm_op));
    std::string help_message = ConcatToString(vm_operations_.at(vm_op), "\n");
    CF_EXPECT(WriteAll(client_stderr, help_message) == help_message.size(),
              "Failed to write the help message");
    cvd::Response response;
    response.mutable_command_response();
    response.mutable_status()->set_code(cvd::Status::OK);
    return response;
  }

  Result<Command> CrosvmCommand(const RequestWithStdio& request,
                                const uid_t uid, const std::string& crosvm_op,
                                const cvd_common::Args& subcmd_args,
                                const cvd_common::Envs& envs) {
    const auto& selector_opts =
        request.Message().command_request().selector_opts();
    const auto selector_args = cvd_common::ConvertToArgs(selector_opts.args());

    auto instance =
        CF_EXPECT(instance_manager_.SelectInstance(selector_args, envs, uid));
    const auto& instance_group = instance.ParentGroup();
    const auto instance_id = instance.InstanceId();
    auto home = instance_group.HomeDir();
    const auto socket_file_path =
        ConcatToString(home, "/cuttlefish_runtime.", instance_id,
                       "/internal/"
                       "crosvm_control.sock");

    auto android_host_out = instance_group.HostArtifactsPath();
    auto crosvm_bin_path = ConcatToString(android_host_out, "/bin/crosvm");

    cvd_common::Args crosvm_args{crosvm_op};
    crosvm_args.insert(crosvm_args.end(), subcmd_args.begin(),
                       subcmd_args.end());
    crosvm_args.push_back(socket_file_path);
    return CF_EXPECT(
        ConstructCvdGenericNonHelpCommand({.bin_file = "crosvm",
                                           .envs = envs,
                                           .cmd_args = std::move(crosvm_args),
                                           .android_host_out = android_host_out,
                                           .home = home,
                                           .verbose = true},
                                          request));
  }

  InstanceManager& instance_manager_;
  SubprocessWaiter& subprocess_waiter_;
  std::mutex interruptible_;
  bool interrupted_ = false;
  std::unordered_map<std::string, const char*> vm_operations_;
};

fruit::Component<fruit::Required<InstanceManager, SubprocessWaiter>>
CvdVmControlComponent() {
  return fruit::createComponent()
      .addMultibinding<CvdServerHandler, CvdVmControlCommandHandler>();
}

}  // namespace cuttlefish
