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

#include <cstdio>
#include <iostream>
#include <string>
#include <vector>

#include <dlfcn.h>

#include <EGL/egl.h>
#include <EGL/eglext.h>

int main(int argc, char* argv[]) {
  (void)argc;
  (void)argv;

  const std::vector<std::string> egl_lib_names = {
      "libEGL.so",
      "libEGL.so.1",
  };

  void* egl_lib = nullptr;
  for (const std::string& egl_lib_name : egl_lib_names) {
    std::cout << "Trying to dlopen " << egl_lib_name << std::endl;

    egl_lib = dlopen(egl_lib_name.c_str(), RTLD_NOW | RTLD_LOCAL);
    if (egl_lib) {
      std::cout << "Opened " << egl_lib_name << std::endl;
      break;
    }
  }
  if (!egl_lib) {
    std::cerr << "Failed to open libEGL." << std::endl;
    return 1;
  }

  auto eglGetProcAddress = reinterpret_cast<PFNEGLGETPROCADDRESSPROC>(
      dlsym(egl_lib, "eglGetProcAddress"));
  if (!eglGetProcAddress) {
    std::cerr << "Failed to dlsym eglGetProcAddress." << std::endl;
    return 1;
  }

  auto LoadEglFunction = [&](const char* name) {
    void* func = dlsym(egl_lib, name);
    if (func == NULL) {
      func = reinterpret_cast<void*>(eglGetProcAddress(name));
    }
    return func;
  };

  auto eglGetError =
      reinterpret_cast<PFNEGLGETERRORPROC>(LoadEglFunction("eglGetError"));
  if (!eglGetError) {
    std::cerr << "Failed to dlsym eglGetError." << std::endl;
    return 1;
  }
  std::cout << "Loaded eglGetError." << std::endl;

  auto eglGetDisplay =
      reinterpret_cast<PFNEGLGETDISPLAYPROC>(LoadEglFunction("eglGetDisplay"));
  if (!eglGetDisplay) {
    std::cerr << "Failed to dlsym eglGetError." << std::endl;
    return 1;
  }
  std::cout << "Loaded eglGetDisplay." << std::endl;

  auto eglQueryString = reinterpret_cast<PFNEGLQUERYSTRINGPROC>(
      LoadEglFunction("eglQueryString"));
  if (!eglQueryString) {
    std::cerr << "Failed to dlsym eglQueryString." << std::endl;
    return 1;
  }
  std::cout << "Loaded eglQueryString." << std::endl;

  auto eglInitialize =
      reinterpret_cast<PFNEGLINITIALIZEPROC>(LoadEglFunction("eglInitialize"));
  if (!eglInitialize) {
    std::cerr << "Failed to dlsym eglInitialize." << std::endl;
    return 1;
  }
  std::cout << "Loaded eglInitialize." << std::endl;

  EGLDisplay display = eglGetDisplay(EGL_DEFAULT_DISPLAY);
  if (display == EGL_NO_DISPLAY) {
    std::cerr << "Failed to get default display." << std::endl;
    return 1;
  }

  EGLint client_version_major = 0;
  EGLint client_version_minor = 0;
  if (eglInitialize(display, &client_version_major, &client_version_minor) !=
      EGL_TRUE) {
    std::cerr << "Failed to initialize." << std::endl;
    return 1;
  }
  std::cout << "Initialized client version " << client_version_major << "."
            << client_version_minor << std::endl;

  const std::string version_string = eglQueryString(display, EGL_VERSION);
  const std::string vendor_string = eglQueryString(display, EGL_VENDOR);
  std::cout << "Found vendor: " << vendor_string
            << " version: " << version_string << std::endl;

  std::cout << "Done." << std::endl;
  return 0;
}