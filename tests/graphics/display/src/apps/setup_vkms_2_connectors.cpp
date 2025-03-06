/*
 * Copyright (C) 2025 The Android Open Source Project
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

#include <log/log.h>
#include <signal.h>
#include <unistd.h>
#include "src/utils/vkms_tester.h"

/*
 * A simple binary that turns on vkms and creates 2 connectors.
 * It works alongside CfValidateVkms to validate the vkms setup.
 */

static volatile bool keep_running = true;
void signal_handler(int) { keep_running = false; }

int main() {
  auto vkmsTester = cuttlefish::VkmsTester::Create(2);
  if (!vkmsTester) {
    ALOGE("Failed to create VkmsTester");
    return -1;
  }

  ALOGI("Connected %i connectors", vkmsTester->getActiveConnectorsCount());

  // Stay running to maintain VKMS setup until signaled to terminate
  signal(SIGHUP, signal_handler);
  while (keep_running) {
    sleep(1);
  }

  return 0;
}
