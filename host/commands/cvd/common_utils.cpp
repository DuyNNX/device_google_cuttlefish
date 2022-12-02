/*
 * Copyright (C) 2022 The Android Open Source Project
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

#include "host/commands/cvd/common_utils.h"

#include <unistd.h>

#include <memory>

#include <android-base/file.h>
#include <android-base/logging.h>

#include "common/libs/fs/shared_buf.h"
#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/contains.h"

namespace cuttlefish {

cvd::Request MakeRequest(const MakeRequestParam& args_and_envs,
                         cvd::WaitBehavior wait_behavior) {
  const auto& args = args_and_envs.cmd_args;
  const auto& env = args_and_envs.env;
  const auto& selector_args = args_and_envs.selector_args;
  cvd::Request request;
  auto command_request = request.mutable_command_request();
  for (const std::string& arg : args) {
    command_request->add_args(arg);
  }
  auto selector_opts = command_request->mutable_selector_opts();
  for (const std::string& selector_arg : selector_args) {
    selector_opts->add_args(selector_arg);
  }

  for (const std::string& e : env) {
    auto eq_pos = e.find('=');
    if (eq_pos == std::string::npos) {
      LOG(WARNING) << "Environment var in unknown format: " << e;
      continue;
    }
    const auto key = e.substr(0, eq_pos);
    const auto value = e.substr(eq_pos + 1);
    (*command_request->mutable_env())[key] = value;
  }

  if (!Contains(command_request->env(), "ANDROID_HOST_OUT")) {
    // see b/254418863
    (*command_request->mutable_env())["ANDROID_HOST_OUT"] =
        android::base::Dirname(android::base::GetExecutableDirectory());
  }

  std::unique_ptr<char, void (*)(void*)> cwd(getcwd(nullptr, 0), &free);
  command_request->set_working_directory(cwd.get());
  command_request->set_wait_behavior(wait_behavior);

  return request;
}

Result<PipedExecutionOutput> PipedExecution(
    const PipedExecutionRedirection& redirection, Command& command) {
  SharedFD stdout_sink;
  SharedFD stderr_sink;
  std::unique_ptr<SharedFD> stdout_read_end =
      redirection.stdout ? std::make_unique<SharedFD>() : nullptr;
  std::unique_ptr<SharedFD> stderr_read_end =
      redirection.stderr ? std::make_unique<SharedFD>() : nullptr;

  if (stdout_read_end) {
    SharedFD::Pipe(stdout_read_end.get(), &stdout_sink);
    command.RedirectStdIO(Subprocess::StdIOChannel::kStdOut, stdout_sink);
  }

  if (stderr_read_end) {
    SharedFD::Pipe(stderr_read_end.get(), &stderr_sink);
    command.RedirectStdIO(Subprocess::StdIOChannel::kStdErr, stderr_sink);
  }

  stdout_sink->Close();
  stderr_sink->Close();

  auto sub_process = command.Start();

  auto buffered_read = [](std::stringstream& out_stream,
                          SharedFD& read_end) -> Result<std::string> {
    constexpr const int kBufSize = 512;
    char buf[kBufSize + 1] = {0};
    while (true) {
      CF_EXPECT(read_end->IsOpen());
      const auto n_read = read_end->Read(buf, kBufSize);
      CF_EXPECT(n_read >= 0);
      if (n_read > 0) {
        buf[n_read] = 0;
        out_stream << buf;
      }
      if (n_read < kBufSize) {
        break;
      }
    }
    return out_stream.str();
  };

  PipedExecutionOutput output;
  if (stdout_read_end) {
    std::stringstream result_stdout;
    output.stdout = CF_EXPECT(buffered_read(result_stdout, *stdout_read_end));
  }
  if (stderr_read_end) {
    std::stringstream result_stderr;
    output.stderr = CF_EXPECT(buffered_read(result_stderr, *stderr_read_end));
  }

  output.successful_termination = (sub_process.Wait() == 0);
  return output;
}

Result<Json::Value> JsonFromString(const std::string& json_in_string) {
  if (json_in_string.empty()) {
    Json::Value empty_value;
    Json::Reader().parse("{}", empty_value);
    return empty_value;
  }
  Json::CharReaderBuilder builder;
  Json::Value json_value;
  std::string error_message;
  std::stringstream json_input_stream{json_in_string};
  CF_EXPECT(Json::parseFromStream(builder, json_input_stream, &json_value,
                                  &error_message),
            "Json Parsing failed : " << error_message);
  return json_value;
}

}  // namespace cuttlefish
