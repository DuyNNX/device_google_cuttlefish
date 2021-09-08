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

#include <optional>
#include <sstream>
#include <thread>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <gflags/gflags.h>

#include "host/libs/graphics_playground/egl.h"
#include "host/libs/graphics_playground/gles.h"

namespace cuttlefish {

void RunEglContextChecks() {
  auto egl_opt = Egl::Load();
  if (!egl_opt) {
    LOG(FATAL) << "Failed to load EGL";
  }
  auto& egl = *egl_opt;

  EGLDisplay display = egl.eglGetDisplay(EGL_DEFAULT_DISPLAY);
  if (display == EGL_NO_DISPLAY) {
    LOG(FATAL) << "Failed to get default display";
  }

  EGLint client_version_major = 0;
  EGLint client_version_minor = 0;
  if (egl.eglInitialize(display,
                        &client_version_major,
                        &client_version_minor) != EGL_TRUE) {
    LOG(FATAL) << "Failed to initialize display.";
    return;
  }
  LOG(VERBOSE) << "Found EGL client version "
               << client_version_major
               << "."
               << client_version_minor;

  const std::string vendor_string = egl.eglQueryString(display, EGL_VENDOR);
  if (vendor_string.empty()) {
    LOG(FATAL) << "Failed to query vendor.";
    return;
  }
  LOG(VERBOSE) << "Found EGL vendor: " << vendor_string;

  const std::string extensions_string = egl.eglQueryString(display, EGL_EXTENSIONS);
  if (extensions_string.empty()) {
    LOG(FATAL) << "Failed to query extensions.";
    return;
  }
  LOG(VERBOSE) << "Found EGL extensions: " << extensions_string;

  if (egl.eglBindAPI(EGL_OPENGL_ES_API) == EGL_FALSE) {
    LOG(FATAL) << "Failed to bind GLES API.";
    return;
  }

  const EGLint attribs[] = {
    // clang-format off
    EGL_SURFACE_TYPE,     EGL_PBUFFER_BIT,
    EGL_RENDERABLE_TYPE,  EGL_OPENGL_ES3_BIT,
    EGL_RED_SIZE,         8,
    EGL_GREEN_SIZE,       8,
    EGL_BLUE_SIZE,        8,
    EGL_ALPHA_SIZE,       8,
    EGL_NONE,
    // clang-format on
  };

  EGLConfig config;
  EGLint num_configs = 0;
  if (egl.eglChooseConfig(display, attribs, &config, 1, &num_configs) != EGL_TRUE) {
    LOG(FATAL) << "Failed to find matching framebuffer config.";
    return;
  }
  LOG(VERBOSE) << "Found matching framebuffer config.";

  const EGLint pbuffer_attribs[] = {
    // clang-format off
    EGL_WIDTH,  720,
    EGL_HEIGHT, 720,
    EGL_NONE,
    // clang-format on
  };

  EGLSurface primary_surface = egl.eglCreatePbufferSurface(display, config, pbuffer_attribs);
  if (primary_surface == EGL_NO_SURFACE) {
    LOG(FATAL) << "Failed to create EGL surface.";
    return;
  }

  const EGLint context_attribs[] = {
    // clang-format off
    EGL_CONTEXT_CLIENT_VERSION, 3,
    EGL_NONE
    // clang-format on
  };

  EGLContext primary_context = egl.eglCreateContext(display, config, EGL_NO_CONTEXT, context_attribs);
  if (primary_context == EGL_NO_CONTEXT) {
    LOG(FATAL) << "Failed to create EGL context.";
    return;
  }

  egl.eglMakeCurrent(display, primary_surface, primary_surface, primary_context);

  auto gles_opt = Gles::Load();
  if (!gles_opt) {
    LOG(FATAL) << "Failed to load GLES";
    return;
  }
  auto& gles = *gles_opt;

  const GLubyte* gles_vendor = gles.glGetString(GL_VENDOR);
  if (gles_vendor == nullptr) {
    LOG(FATAL) << "Failed to get GLES vendor";
    return;
  }
  LOG(VERBOSE) << "Found GLES vendor: " << gles_vendor;

  for (int i = 0; i < 100; i++) {
    LOG(VERBOSE) << "Making secondary context/surface " << i;

    std::thread secondary_thread([&]{
      EGLSurface secondary_surface = egl.eglCreatePbufferSurface(display, config, pbuffer_attribs);
      if (secondary_surface == EGL_NO_SURFACE) {
        LOG(FATAL) << "Failed to create secondary EGL surface.";
        return;
      }

      EGLContext secondary_context = egl.eglCreateContext(display, config, primary_context, context_attribs);
      if (secondary_context == EGL_NO_CONTEXT) {
        LOG(FATAL) << "Failed to create secondary EGL context.";
        return;
      }

      if (egl.eglMakeCurrent(display, secondary_surface, secondary_surface, secondary_context) == EGL_FALSE) {
        LOG(FATAL) << "Failed to make secondary EGL context/surface current.";
        return;
      }

      LOG(VERBOSE) << "Making texture next...";
      std::this_thread::sleep_for(std::chrono::seconds(5));

      GLuint tex = 0;
      gles.glGenTextures(1, &tex);
      gles.glBindTexture(GL_TEXTURE_2D, tex);
      gles.glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA, 720, 720, 0, GL_RGBA, GL_UNSIGNED_BYTE, 0);
      gles.glDeleteTextures(1, &tex);

      LOG(VERBOSE) << "Created texture...";
      std::this_thread::sleep_for(std::chrono::seconds(5));

      if (egl.eglMakeCurrent(display, EGL_NO_CONTEXT, EGL_NO_CONTEXT, EGL_NO_SURFACE) == EGL_FALSE) {
        LOG(FATAL) << "Failed to make secondary EGL context/surface current.";
        return;
      }

      if (egl.eglDestroyContext(display, secondary_context) == EGL_FALSE) {
        LOG(FATAL) << "Failed to destroy secondary EGL context.";
        return;
      }

      if (egl.eglDestroySurface(display, secondary_surface) == EGL_FALSE) {
        LOG(FATAL) << "Failed to destroy secondary EGL surface.";
        return;
      }

      std::this_thread::sleep_for(std::chrono::seconds(1));
    });

    secondary_thread.join();
  }
}

void Run() {
  LOG(INFO) << "Running graphics playground!";

  RunEglContextChecks();

  LOG(INFO) << "Finished running graphics playground!";
}

} // namespace cuttlefish

int main(int argc, char* argv[]) {
  ::android::base::InitLogging(argv, android::base::StdioLogger);
  ::android::base::SetMinimumLogSeverity(android::base::VERBOSE);
  ::gflags::ParseCommandLineFlags(&argc, &argv, true);
  ::cuttlefish::Run();
}