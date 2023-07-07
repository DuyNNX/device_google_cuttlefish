//
// Copyright (C) 2023 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

#include <android-base/logging.h>
#include <fruit/fruit.h>

#include "screen_recorder_impl.h"

namespace cuttlefish {

void ScreenRecorderImpl::LogSomething() {
  LOG(INFO) << "You're right!";
}

fruit::Component<ScreenRecorder> launchScreenRecorderComponent() {
  return fruit::createComponent()
      .bind<ScreenRecorder, ScreenRecorderImpl>();
}

}  // namespace cuttlefish
