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

#include "host/libs/graphics_playground/egl.h"

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <GLES/gl.h>

namespace {

constexpr const char kEglLib[] = "libEGL.so";

}  // namespace

/*static*/
std::optional<Egl> Egl::Load() {
  auto lib_opt = Lib::Load(kEglLib);
  if (!lib_opt) {
    return std::nullopt;
  }

  Egl egl;
  egl.lib_ = std::move(*lib_opt);

  #define LOAD_EGL_FUNCTION_POINTER(return_type, function_name, signature)  \
    egl.function_name =                                                     \
      reinterpret_cast<return_type(GL_APIENTRY*) signature>(                \
        egl.lib_.GetSymbol(#function_name));                                \
    if (egl.function_name == nullptr) {                                     \
      egl.function_name =                                                   \
        reinterpret_cast<return_type(GL_APIENTRY*) signature>(              \
          egl.eglGetProcAddress(#function_name));                           \
    }                                                                       \
    if (egl.function_name == nullptr) {                                     \
      LOG(VERBOSE) << "Failed to load EGL function: " << #function_name;    \
    } else {                                                                \
      LOG(VERBOSE) << "Loaded EGL function: " << #function_name;            \
    }                                                                       \

  FOR_EACH_EGL_FUNCTION(LOAD_EGL_FUNCTION_POINTER);

  return std::move(egl);
}