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

#pragma once

#include <memory>

#include "guest/hals/hwcomposer/gralloc_utils.h"
#include "guest/hals/hwcomposer/hwcomposer.h"
#include "guest/hals/hwcomposer/hwcomposer_2_layer.h"
#include "guest/hals/hwcomposer/screen_view.h"

namespace cuttlefish {

class BaseComposer {
 public:
  BaseComposer(std::unique_ptr<ScreenView> screen_view);
  virtual ~BaseComposer() = default;

  virtual bool CanComposeLayer(CuttlefishHwcLayer* layer);

  virtual bool ComposeLayers(std::uint32_t display_number,
                             const std::vector<CuttlefishHwcLayer*>& layers);

protected:
  std::uint32_t screen_view_buffer_size_;
  std::unique_ptr<ScreenView> screen_view_;
  Gralloc gralloc_;
};

}  // namespace cuttlefish
