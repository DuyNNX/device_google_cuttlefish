/*
 * Copyright (C) 2016 The Android Open Source Project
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

#include "guest/hals/hwcomposer/base_composer.h"

#include <string.h>

#include <cutils/properties.h>
#include <log/log.h>

namespace cuttlefish {

BaseComposer::BaseComposer(std::unique_ptr<ScreenView> screen_view)
    : screen_view_buffer_size_(ScreenView::ScreenSizeBytes(0)),
      screen_view_(std::move(screen_view)), gralloc_() {}

bool BaseComposer::CanComposeLayer(CuttlefishHwcLayer* /*layer*/) {
    return true;
}

bool BaseComposer::ComposeLayers(std::uint32_t /*display_number*/,
                                 const std::vector<CuttlefishHwcLayer*>& /*layers*/) {
    return true;
}

}  // namespace cuttlefish
