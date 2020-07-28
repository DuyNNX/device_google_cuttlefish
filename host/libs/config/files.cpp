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

#include "common/libs/utils/files.h"
#include "host/libs/config/files.h"

namespace cuttlefish {

using InstanceSpecific = CuttlefishConfig::InstanceSpecific;

std::string touch_socket_path(const InstanceSpecific& instance) {
  return instance.PerInstanceInternalPath("touch.sock");
}

std::string keyboard_socket_path(const InstanceSpecific& instance) {
  return instance.PerInstanceInternalPath("keyboard.sock");
}

std::string frames_socket_path(const InstanceSpecific& instance) {
  return instance.PerInstanceInternalPath("frames.sock");
}

std::string access_kregistry_path(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("access-kregistry"));
}

std::string pstore_path(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("pstore"));
}

std::string console_path(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("console"));
}

std::string logcat_path(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("logcat"));
}

std::string launcher_monitor_socket_path(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("launcher_monitor.sock"));
}

std::string launcher_log_path(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("launcher.log"));
}

std::string sdcard_path(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("sdcard.img"));
}

std::string kernel_log_pipe_name(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("kernel-log-pipe"));
}

std::string console_in_pipe_name(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("console-in-pipe"));
}

std::string console_out_pipe_name(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("console-out-pipe"));
}

std::string logcat_pipe_name(const InstanceSpecific& instance) {
  return AbsolutePath(instance.PerInstanceInternalPath("logcat-pipe"));
}

}
