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

#include "host/libs/graphics_playground/gles.h"

#include <android-base/logging.h>
#include <android-base/strings.h>

namespace {

constexpr const char kGles2Lib[] = "libGLESv2.so";

}  // namespace

/*static*/ std::optional<Gles> Gles::Load() {
  auto lib_opt = Lib::Load(kGles2Lib);
  if (!lib_opt) {
    return std::nullopt;
  }

  Gles gles;
  gles.lib_ = std::move(*lib_opt);

#define LOAD_GLES_FUNCTION_POINTER(return_type, function_name, signature, \
                                   args)                                  \
  gles.function_name = reinterpret_cast<return_type(*) signature>(        \
      gles.lib_.GetSymbol(#function_name));                               \
  if (gles.function_name == nullptr) {                                    \
    gles.function_name = reinterpret_cast<return_type(*) signature>(      \
        gles.lib_.GetSymbol(#function_name));                             \
  }                                                                       \
  if (gles.function_name == nullptr) {                                    \
    gles.function_name = reinterpret_cast<return_type(*) signature>(      \
        gles.lib_.GetSymbol(#function_name "OES"));                       \
  }                                                                       \
  if (gles.function_name == nullptr) {                                    \
    gles.function_name = reinterpret_cast<return_type(*) signature>(      \
        gles.lib_.GetSymbol(#function_name "EXT"));                       \
  }                                                                       \
  if (gles.function_name == nullptr) {                                    \
    gles.function_name = reinterpret_cast<return_type(*) signature>(      \
        gles.lib_.GetSymbol(#function_name "ARB"));                       \
  }                                                                       \
  if (gles.function_name == nullptr) {                                    \
    LOG(VERBOSE) << "Failed to load GLES function: " << #function_name;   \
  } else {                                                                \
    LOG(VERBOSE) << "Loaded GLES function: " << #function_name;           \
  }

  FOR_EACH_GLES_FUNCTION(LOAD_GLES_FUNCTION_POINTER);

  return std::move(gles);
}

/*static*/ std::optional<Gles> Gles::LoadFromEgl(Egl* egl) {
  auto lib_opt = Lib::Load(kGles2Lib);
  if (!lib_opt) {
    return std::nullopt;
  }

  Gles gles;

#define LOAD_GLES_FUNCTION_POINTER_FROM_EGL(return_type, function_name,   \
                                            signature, args)              \
  gles.function_name = reinterpret_cast<return_type(*) signature>(        \
      egl->eglGetProcAddress(#function_name));                            \
  if (gles.function_name == nullptr) {                                    \
    LOG(VERBOSE) << "Failed to load GLES function: " << #function_name;   \
  } else {                                                                \
    LOG(VERBOSE) << "Loaded GLES function: " << #function_name;           \
  }

  FOR_EACH_GLES_FUNCTION(LOAD_GLES_FUNCTION_POINTER_FROM_EGL);

  return std::move(gles);
}