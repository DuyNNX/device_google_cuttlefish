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

#pragma once

#include <cstdint>
#include <string>

#include "common/libs/fs/shared_fd.h"
#include "common/libs/utils/result.h"

namespace cuttlefish {
namespace process_monitor_impl {

enum class ParentToChildMessageType : std::uint8_t {
  kStop = 1,
  kHostResume = 2,
  kHostSuspend = 3,
  kHostSnapshotTake = 4,
  kError = 5,
};

enum class ChildToParentResponseType : std::uint8_t {
  kSuccess = 0,
  kFailure = 1,
};

class ParentToChildMessage {
 public:
  ParentToChildMessage(const ParentToChildMessageType type);
  ParentToChildMessage(const ParentToChildMessageType type, const std::string&);
  Result<void> Write(const SharedFD& fd);
  static Result<ParentToChildMessage> Read(const SharedFD& fd);
  bool Stop() const { return type_ == ParentToChildMessageType::kStop; }
  auto Type() const { return type_; }
  auto ExtraData() const { return extra_data_; }

 private:
  ParentToChildMessageType type_;
  std::string extra_data_;
};

class ChildToParentResponse {
 public:
  ChildToParentResponse(const ChildToParentResponseType type);
  Result<void> Write(const SharedFD& fd);
  static Result<ChildToParentResponse> Read(const SharedFD& fd);
  bool Success() const { return type_ == ChildToParentResponseType::kSuccess; }

 private:
  ChildToParentResponseType type_;
};

}  // namespace process_monitor_impl
}  // namespace cuttlefish
