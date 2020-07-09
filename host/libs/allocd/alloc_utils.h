/*
 * Copyright (C) 2018 The Android Open Source Project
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

#include <pwd.h>
#include <sys/wait.h>
#include <unistd.h>

#include <atomic>
#include <optional>
#include <sstream>

#include "Request.h"
#include "Response.h"
#include "common/libs/fs/shared_fd.h"

namespace cuttlefish {
static constexpr char defaultLocation[] = "/tmp/cttlfsh_allocd.sock";
static constexpr int socket_mode = 0666;

int run_external_command(std::string command);

bool add_tap_iface(std::string name);

bool bring_up_iface(std::string name);

bool shutdown_iface(std::string name);

bool delete_iface(std::string name);

bool create_tap(std::string name);

bool destroy_tap(std::string name);

std::optional<std::string> getUserName(uid_t uid);
}  // namespace cuttlefish
