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
#pragma once

#include <arpa/inet.h>
#include <sys/socket.h>
#include <sys/types.h>
#include <unistd.h>

#include <cassert>
#include <chrono>
#include <iostream>
#include <mutex>
#include <optional>
#include <set>
#include <sstream>
#include <string>
#include <thread>
#include <type_traits>
#include <vector>

#include <android-base/logging.h>
#include <gflags/gflags.h>

#include "common/libs/confui/confui.h"
#include "common/libs/fs/shared_fd.h"
#include "host/commands/kernel_log_monitor/utils.h"
#include "host/libs/config/cuttlefish_config.h"
#include "host/libs/config/logging.h"

using std::cin;
using std::cout;
using std::endl;
using namespace std::chrono_literals;
using cuttlefish::confui::packet::ReadPayload;
using cuttlefish::confui::packet::WritePayload;

namespace cuttlefish {
namespace confui {
using namespace packet;

std::uint32_t GetCode(std::string s);
std::string ToCmd(std::uint32_t n);
std::string ToCmd(ConfUiCmd n);

std::ostream& operator<<(std::ostream& out, const Payload& p);

std::tuple<std::string, bool, std::uint32_t, std::string> ParseFromString(
    const std::string& line);
void HandleCmd(cuttlefish::SharedFD socket, std::string cmd, bool f,
               std::uint32_t len, std::string msg);
}  // namespace confui
}  // namespace cuttlefish
