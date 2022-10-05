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

#pragma once
#include "host/commands/assemble_cvd/flags_defaults.h"
#include "host/libs/config/cuttlefish_config.h"

#define CF_DEFAULTS_NAME "profileName"
// Graphics display default parameters
#define CF_DEFAULTS_DPI 0
#define CF_DEFAULTS_REFRESH_RATE_HZ 60
#define CF_DEFAULTS_X_RES 0
#define CF_DEFAULTS_Y_RES 0

#define CF_DEFAULTS_CONFIG "phone"

#define CF_DEFAULTS_WEBRTC_DEVICE_ID_CALC(instanceId) \
  "cvd-" + std::to_string(instanceId)

#define CF_DEFAULTS_BLANK_METADATA_IMAGE_MB_INT 64
#define CF_DEFAULTS_BLANK_SDCARD_IMAGE_MB_INT 2048