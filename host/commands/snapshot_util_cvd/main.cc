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

#include <exception>
#include <filesystem>
#include <iostream>
#include <optional>
#include <set>
#include <string>
#include <vector>

#include <android-base/file.h>
#include <android-base/logging.h>
#include <android-base/parseint.h>
#include <android-base/strings.h>
#include <fmt/core.h>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/contains.h"
#include "common/libs/utils/files.h"
#include "common/libs/utils/flag_parser.h"
#include "common/libs/utils/result.h"
#include "host/commands/snapshot_util_cvd/parse.h"
#include "host/libs/command_util/util.h"
#include "host/libs/config/cuttlefish_config.h"
#include "run_cvd.pb.h"

namespace cuttlefish {
namespace {

Result<std::string> SerializeSuspendRequest() {
  run_cvd::ExtendedLauncherAction action_proto;
  action_proto.mutable_suspend();
  std::string serialized;
  CF_EXPECT(action_proto.SerializeToString(&serialized),
            "Failed to serialize Suspend Request protobuf.");
  return serialized;
}

Result<std::string> SerializeResumeRequest() {
  run_cvd::ExtendedLauncherAction action_proto;
  action_proto.mutable_resume();
  std::string serialized;
  CF_EXPECT(action_proto.SerializeToString(&serialized),
            "Failed to serialize Resume Request protobuf.");
  return serialized;
}

Result<std::string> SerializeSnapshotTakeRequest(
    const std::string& snapshot_path) {
  run_cvd::ExtendedLauncherAction action_proto;
  auto* snapshot_take_request = action_proto.mutable_snapshot_take();
  snapshot_take_request->add_snapshot_path(snapshot_path);
  std::string serialized;
  CF_EXPECT(action_proto.SerializeToString(&serialized),
            "Failed to serialize Resume Request protobuf.");
  return serialized;
}

struct RequestInfo {
  std::string serialized_data;
  ExtendedActionType extended_action_type;
};
Result<RequestInfo> SerializeRequest(const SnapshotCmd subcmd,
                                     const std::string& snapshot_path) {
  switch (subcmd) {
    case SnapshotCmd::kSuspend: {
      return RequestInfo{
          .serialized_data = CF_EXPECT(SerializeSuspendRequest()),
          .extended_action_type = ExtendedActionType::kSuspend,
      };
      break;
    }
    case SnapshotCmd::kResume: {
      return RequestInfo{
          .serialized_data = CF_EXPECT(SerializeResumeRequest()),
          .extended_action_type = ExtendedActionType::kResume,
      };
      break;
    }
    case SnapshotCmd::kSnapshotTake: {
      CF_EXPECT(!snapshot_path.empty(),
                "Snapshot operation requires snapshot_path");
      return RequestInfo{
          .serialized_data =
              CF_EXPECT(SerializeSnapshotTakeRequest(snapshot_path)),
          .extended_action_type = ExtendedActionType::kSnapshotTake,
      };
      break;
    }
    default:
      return CF_ERR("Operation not supported.");
  }
}

Result<std::string> ToAbsolutePath(const std::string& snapshot_path) {
  const InputPathForm default_path_form{
      .current_working_dir = std::nullopt,
      .home_dir = std::nullopt,
      .path_to_convert = snapshot_path,
      .follow_symlink = false,
  };
  return CF_EXPECTF(
      EmulateAbsolutePath(default_path_form),
      "The snapshot path, \"{}\", cannot be converted to an absolute path",
      snapshot_path);
}

Result<std::string> HandleSnapshotPath(std::string parsed_path) {
  if (!parsed_path.empty()) {
    parsed_path = CF_EXPECT(ToAbsolutePath(parsed_path));
  }
  // make sure the snapshot directory exists
  CF_EXPECT(!parsed_path.empty(), "Snapshot operation requires snapshot path.");
  CF_EXPECTF(EnsureDirectoryExistsAllTheWay(parsed_path),
             "Failed to ensure that snapshot directory {} exists", parsed_path);

  return parsed_path;
}

Result<void> InstanceIdSanity(const CuttlefishConfig* config,
                              const std::vector<int>& instance_nums) {
  // check if all instance nums are sane
  std::set<int> ids_in_config;
  for (const auto& instance_config : config->Instances()) {
    int id;
    CF_EXPECT(android::base::ParseInt(instance_config.id(), &id));
    ids_in_config.insert(id);
  }
  for (const auto i : instance_nums) {
    CF_EXPECTF(Contains(ids_in_config, i),
               "Given ID {} does not belong to this group", i);
  }
  return {};
}

Result<void> CopyExcept(const std::filesystem::path& src,
                        const std::filesystem::path& dst,
                        const std::string& excluded_dir) {
  for (const auto& entry_in_dir : std::filesystem::directory_iterator(src)) {
    if (entry_in_dir.path().string() == excluded_dir) {
      LOG(INFO) << "Ignoreing " << entry_in_dir.path().string();
      continue;
    }
    auto relative_path = std::filesystem::relative(entry_in_dir, src);
    const auto destination_path = dst / relative_path;
    const auto destination_parent_path = dst / relative_path.parent_path();
    std::filesystem::copy_options options =
        std::filesystem::copy_options::overwrite_existing |
        std::filesystem::copy_options::recursive;
    std::error_code error_code;
    std::filesystem::copy(entry_in_dir.path(), destination_path, options,
                          error_code);
    CF_EXPECTF(error_code.value() == 0, "Error code is {} that is {}",
               error_code.value(), error_code.message());
  }
  return {};
}

/**
 * Save non-instance-specific host files that belong to the group
 *
 */
Result<void> HandleHostGroupFiles(const CuttlefishConfig* config,
                                  const std::vector<int>&,
                                  const std::string& snapshot_dir) {
  std::string home_dir = getenv("HOME");
  CF_EXPECT(!home_dir.empty(), "HOME is required.");
  CF_EXPECT(android::base::Realpath(std::string(home_dir), &home_dir));
  auto home_dir_path = std::filesystem::path(home_dir);

  std::string instance_dir = config->InstancesPath("x");
  // removed "/x" to get the instance directory path
  instance_dir.pop_back();
  instance_dir.pop_back();
  CF_EXPECT(android::base::Realpath(std::string(instance_dir), &instance_dir));
  std::string cuttlefish_root_dir = config->root_dir();
  CF_EXPECT(android::base::Realpath(std::string(cuttlefish_root_dir),
                                    &cuttlefish_root_dir));
  const auto cuttlefish_root_dir_path =
      std::filesystem::path(cuttlefish_root_dir);

  const bool is_home_parent_of_root =
      (cuttlefish_root_dir_path.parent_path().string() == home_dir);
  const bool is_home_root = (cuttlefish_root_dir == home_dir);
  CF_EXPECTF(is_home_root || is_home_parent_of_root,
             "HOME dir, \"{}\" may not be a cuttlefish home", home_dir);

  const auto snapshot_path = std::filesystem::path(snapshot_dir);
  CF_EXPECT(CopyExcept(home_dir_path, snapshot_path, cuttlefish_root_dir));

  std::string_view root_dir_view(cuttlefish_root_dir);
  std::string_view home_dir_view(home_dir);
  CF_EXPECT(android::base::ConsumePrefix(&root_dir_view, home_dir_view),
            "HOME dir must be an ancestor directory of cuttlefish root dir.");

  const auto home_root_relative_path =
      std::filesystem::relative(cuttlefish_root_dir_path, home_dir_path);
  LOG(INFO) << "Cal relative = " << home_root_relative_path.string();
  if (true) std::exit(99);
  return {};
}

Result<void> SnapshotCvdMain(std::vector<std::string> args) {
  CF_EXPECT(!args.empty(), "No arguments was given");
  const auto prog_path = args.front();
  args.erase(args.begin());
  auto parsed = CF_EXPECT(Parse(args));
  const CuttlefishConfig* config =
      CF_EXPECT(CuttlefishConfig::Get(), "Failed to obtain config object");

  // make sure the snapshot directory exists
  if (parsed.cmd == SnapshotCmd::kSnapshotTake) {
    LOG(INFO) << "Handling kSnapshotTake in Main()";
    parsed.snapshot_path = CF_EXPECT(HandleSnapshotPath(parsed.snapshot_path));
    CF_EXPECT(InstanceIdSanity(config, parsed.instance_nums),
              "Instance Id checking failed");
    LOG(INFO) << "Handling group files";
    CF_EXPECT(HandleHostGroupFiles(config, parsed.instance_nums,
                                   parsed.snapshot_path),
              "Failed in HandleHostGroupFiles()");
    if (true) std::exit(100);
  }

  for (const auto instance_num : parsed.instance_nums) {
    SharedFD monitor_socket = CF_EXPECT(
        GetLauncherMonitor(*config, instance_num, parsed.wait_for_launcher));

    LOG(INFO) << "Requesting " << parsed.cmd << " for instance #"
              << instance_num;
    auto [serialized_data, extended_type] =
        CF_EXPECT(SerializeRequest(parsed.cmd, parsed.snapshot_path));
    CF_EXPECT(
        WriteLauncherActionWithData(monitor_socket, LauncherAction::kExtended,
                                    extended_type, std::move(serialized_data)));
    LOG(INFO) << "Wrote the extended serialized data and reading response";
    LauncherResponse response = CF_EXPECT(ReadLauncherResponse(monitor_socket));
    LOG(INFO) << "Read the response:  " << (int)LauncherResponse::kSuccess;
    CF_EXPECTF(response == LauncherResponse::kSuccess,
               "Received \"{}\" response from launcher monitor for \""
               "{}\" request.",
               static_cast<char>(response), static_cast<int>(parsed.cmd));
    LOG(INFO) << parsed.cmd << " was successful for instance #" << instance_num;
  }
  return {};
}

}  // namespace
}  // namespace cuttlefish

int main(int argc, char** argv) {
  ::android::base::InitLogging(argv, android::base::StderrLogger);
  std::vector<std::string> all_args = cuttlefish::ArgsToVec(argc, argv);
  auto result = cuttlefish::SnapshotCvdMain(std::move(all_args));
  if (!result.ok()) {
    LOG(ERROR) << result.error().Trace();
    return EXIT_FAILURE;
  }
  return EXIT_SUCCESS;
}
