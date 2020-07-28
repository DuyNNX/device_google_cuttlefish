/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {

std::string touch_socket_path(const CuttlefishConfig::InstanceSpecific&);
std::string keyboard_socket_path(const CuttlefishConfig::InstanceSpecific&);
std::string frames_socket_path(const CuttlefishConfig::InstanceSpecific&);
std::string access_kregistry_path(const CuttlefishConfig::InstanceSpecific&);
std::string pstore_path(const CuttlefishConfig::InstanceSpecific&);
std::string console_path(const CuttlefishConfig::InstanceSpecific&);
std::string logcat_path(const CuttlefishConfig::InstanceSpecific&);
std::string launcher_monitor_socket_path(const CuttlefishConfig::InstanceSpecific&);
std::string launcher_log_path(const CuttlefishConfig::InstanceSpecific&);
std::string sdcard_path(const CuttlefishConfig::InstanceSpecific&);
std::string kernel_log_pipe_name(const CuttlefishConfig::InstanceSpecific&);
std::string console_in_pipe_name(const CuttlefishConfig::InstanceSpecific&);
std::string console_out_pipe_name(const CuttlefishConfig::InstanceSpecific&);
std::string logcat_pipe_name(const CuttlefishConfig::InstanceSpecific&);

}
