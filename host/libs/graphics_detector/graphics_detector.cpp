/*
 * Copyright (C) 2020 The Android Open Source Project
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

#include "host/libs/graphics_detector/graphics_detector.h"

#include <sstream>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <dlfcn.h>
#include <sys/wait.h>

#include "host/libs/graphics_detector/gles.h"
#include "host/libs/graphics_detector/egl.h"
#include "host/libs/graphics_detector/vk.h"
#include "host/libs/graphics_detector/graphics_detector_utils.h"
#include "host/libs/graphics_detector/graphics_quirk_precision_qualifiers_on_yuv_samplers.h"

namespace cuttlefish {
namespace {

constexpr const char kSurfacelessContextExt[] = "EGL_KHR_surfaceless_context";

class Closer {
public:
  Closer(std::function<void()> on_close) : on_close_(on_close) {}
  ~Closer() { on_close_(); }

private:
  std::function<void()> on_close_;
};

void PopulateEglAndGlesAvailability(GraphicsAvailability* availability) {
  auto egl = Egl::Load();
  if (!egl) {
    LOG(DEBUG) << "Failed to load EGL library.";
    return;
  }
  LOG(DEBUG) << "Loaded EGL library.";
  availability->has_egl = true;

  EGLDisplay display = egl->eglGetDisplay(EGL_DEFAULT_DISPLAY);
  if (display != EGL_NO_DISPLAY) {
    LOG(DEBUG) << "Found default display.";
  } else {
    LOG(DEBUG) << "Failed to get default display. " << egl->eglGetError()
                 << ". Attempting to get surfaceless display via "
                 << "eglGetPlatformDisplayEXT(EGL_PLATFORM_SURFACELESS_MESA)";

    if (egl->eglGetPlatformDisplayEXT == nullptr) {
      LOG(DEBUG) << "Failed to find function eglGetPlatformDisplayEXT";
    } else {
      display = egl->eglGetPlatformDisplayEXT(EGL_PLATFORM_SURFACELESS_MESA,
                                              EGL_DEFAULT_DISPLAY, NULL);
    }
  }

  if (display == EGL_NO_DISPLAY) {
    LOG(DEBUG) << "Failed to find display.";
    return;
  }

  EGLint client_version_major = 0;
  EGLint client_version_minor = 0;
  if (egl->eglInitialize(display,
                         &client_version_major,
                         &client_version_minor) != EGL_TRUE) {
    LOG(DEBUG) << "Failed to initialize display.";
    return;
  }
  LOG(DEBUG) << "Initialized display.";

  const std::string version_string = egl->eglQueryString(display, EGL_VERSION);
  if (version_string.empty()) {
    LOG(DEBUG) << "Failed to query client version.";
    return;
  }
  LOG(DEBUG) << "Found version: " << version_string;
  availability->egl_version = version_string;

  const std::string vendor_string = egl->eglQueryString(display, EGL_VENDOR);
  if (vendor_string.empty()) {
    LOG(DEBUG) << "Failed to query vendor.";
    return;
  }
  LOG(DEBUG) << "Found vendor: " << vendor_string;
  availability->egl_vendor = vendor_string;

  const std::string extensions_string = egl->eglQueryString(display, EGL_EXTENSIONS);
  if (extensions_string.empty()) {
    LOG(DEBUG) << "Failed to query extensions.";
    return;
  }
  LOG(DEBUG) << "Found extensions: " << extensions_string;
  availability->egl_extensions = extensions_string;

  if (extensions_string.find(kSurfacelessContextExt) == std::string::npos) {
    LOG(DEBUG) << "Failed to find extension EGL_KHR_surfaceless_context.";
    return;
  }

  const std::string display_apis_string = egl->eglQueryString(display,
                                                              EGL_CLIENT_APIS);
  if (display_apis_string.empty()) {
    LOG(DEBUG) << "Failed to query display apis.";
    return;
  }
  LOG(DEBUG) << "Found display apis: " << display_apis_string;

  if (egl->eglBindAPI(EGL_OPENGL_ES_API) == EGL_FALSE) {
    LOG(DEBUG) << "Failed to bind GLES API.";
    return;
  }
  LOG(DEBUG) << "Bound GLES API.";

  const EGLint framebuffer_config_attributes[] = {
    EGL_SURFACE_TYPE, EGL_PBUFFER_BIT,
    EGL_RENDERABLE_TYPE, EGL_OPENGL_ES2_BIT,
    EGL_RED_SIZE, 1,
    EGL_GREEN_SIZE, 1,
    EGL_BLUE_SIZE, 1,
    EGL_ALPHA_SIZE, 0,
    EGL_NONE,
  };

  EGLConfig framebuffer_config;
  EGLint num_framebuffer_configs = 0;
  if (egl->eglChooseConfig(display,
                           framebuffer_config_attributes,
                           &framebuffer_config,
                           1,
                           &num_framebuffer_configs) != EGL_TRUE) {
    LOG(DEBUG) << "Failed to find matching framebuffer config.";
    return;
  }
  LOG(DEBUG) << "Found matching framebuffer config.";

  const EGLint gles2_context_attributes[] = {
    EGL_CONTEXT_CLIENT_VERSION, 2,
    EGL_NONE
  };
  EGLContext gles2_context = egl->eglCreateContext(display,
                                                  framebuffer_config,
                                                  EGL_NO_CONTEXT,
                                                  gles2_context_attributes);
  if (gles2_context == EGL_NO_CONTEXT) {
    LOG(DEBUG) << "Failed to create EGL context.";
  } else {
    LOG(DEBUG) << "Created EGL context.";
    Closer context_closer([&]() { egl->eglDestroyContext(display, gles2_context); });

    if (egl->eglMakeCurrent(display,
                            EGL_NO_SURFACE,
                            EGL_NO_SURFACE,
                            gles2_context) != EGL_TRUE) {
      LOG(DEBUG) << "Failed to make GLES2 context current.";
      return;
    }
    LOG(DEBUG) << "Make GLES2 context current.";
    availability->can_init_gles2_on_egl_surfaceless = true;

    auto gles = Gles::LoadFromEgl(&*egl);
    if (!gles) {
      LOG(DEBUG) << "Failed to load GLES library.";
      return;
    }

    const GLubyte* gles2_vendor = gles->glGetString(GL_VENDOR);
    if (gles2_vendor == nullptr) {
      LOG(DEBUG) << "Failed to query GLES2 vendor.";
      return;
    }
    const std::string gles2_vendor_string((const char*)gles2_vendor);
    LOG(DEBUG) << "Found GLES2 vendor: " << gles2_vendor_string;
    availability->gles2_vendor = gles2_vendor_string;

    const GLubyte* gles2_version = gles->glGetString(GL_VERSION);
    if (gles2_version == nullptr) {
      LOG(DEBUG) << "Failed to query GLES2 vendor.";
      return;
    }
    const std::string gles2_version_string((const char*)gles2_version);
    LOG(DEBUG) << "Found GLES2 version: " << gles2_version_string;
    availability->gles2_version = gles2_version_string;

    const GLubyte* gles2_renderer = gles->glGetString(GL_RENDERER);
    if (gles2_renderer == nullptr) {
      LOG(DEBUG) << "Failed to query GLES2 renderer.";
      return;
    }
    const std::string gles2_renderer_string((const char*)gles2_renderer);
    LOG(DEBUG) << "Found GLES2 renderer: " << gles2_renderer_string;
    availability->gles2_renderer = gles2_renderer_string;

    const GLubyte* gles2_extensions = gles->glGetString(GL_EXTENSIONS);
    if (gles2_extensions == nullptr) {
      LOG(DEBUG) << "Failed to query GLES2 extensions.";
      return;
    }
    const std::string gles2_extensions_string((const char*)gles2_extensions);
    LOG(DEBUG) << "Found GLES2 extensions: " << gles2_extensions_string;
    availability->gles2_extensions = gles2_extensions_string;
  }

  const EGLint gles3_context_attributes[] = {
    EGL_CONTEXT_CLIENT_VERSION, 3,
    EGL_NONE
  };
  EGLContext gles3_context = egl->eglCreateContext(display,
                                                   framebuffer_config,
                                                   EGL_NO_CONTEXT,
                                                   gles3_context_attributes);
  if (gles3_context == EGL_NO_CONTEXT) {
    LOG(DEBUG) << "Failed to create GLES3 context.";
  } else {
    LOG(DEBUG) << "Created GLES3 context.";
    Closer context_closer([&]() { egl->eglDestroyContext(display, gles3_context); });

    if (egl->eglMakeCurrent(display,
                            EGL_NO_SURFACE,
                            EGL_NO_SURFACE,
                            gles3_context) != EGL_TRUE) {
      LOG(DEBUG) << "Failed to make GLES3 context current.";
      return;
    }
    LOG(DEBUG) << "Make GLES3 context current.";
    availability->can_init_gles3_on_egl_surfaceless = true;

    auto gles = Gles::LoadFromEgl(&*egl);
    if (!gles) {
      LOG(DEBUG) << "Failed to load GLES library.";
      return;
    }

    const GLubyte* gles3_vendor = gles->glGetString(GL_VENDOR);
    if (gles3_vendor == nullptr) {
      LOG(DEBUG) << "Failed to query GLES3 vendor.";
      return;
    }
    const std::string gles3_vendor_string((const char*)gles3_vendor);
    LOG(DEBUG) << "Found GLES3 vendor: " << gles3_vendor_string;
    availability->gles3_vendor = gles3_vendor_string;

    const GLubyte* gles3_version = gles->glGetString(GL_VERSION);
    if (gles3_version == nullptr) {
      LOG(DEBUG) << "Failed to query GLES2 vendor.";
      return;
    }
    const std::string gles3_version_string((const char*)gles3_version);
    LOG(DEBUG) << "Found GLES3 version: " << gles3_version_string;
    availability->gles3_version = gles3_version_string;

    const GLubyte* gles3_renderer = gles->glGetString(GL_RENDERER);
    if (gles3_renderer == nullptr) {
      LOG(DEBUG) << "Failed to query GLES3 renderer.";
      return;
    }
    const std::string gles3_renderer_string((const char*)gles3_renderer);
    LOG(DEBUG) << "Found GLES3 renderer: " << gles3_renderer_string;
    availability->gles3_renderer = gles3_renderer_string;

    const GLubyte* gles3_extensions = gles->glGetString(GL_EXTENSIONS);
    if (gles3_extensions == nullptr) {
      LOG(DEBUG) << "Failed to query GLES3 extensions.";
      return;
    }
    const std::string gles3_extensions_string((const char*)gles3_extensions);
    LOG(DEBUG) << "Found GLES3 extensions: " << gles3_extensions_string;
    availability->gles3_extensions = gles3_extensions_string;
  }
}

void PopulateVulkanAvailability(GraphicsAvailability* availability) {
  auto vk = Vk::Load();
  if (!vk) {
    LOG(DEBUG) << "Failed to Vulkan library.";
    return;
  }
  LOG(DEBUG) << "Loaded Vulkan library.";
  availability->has_vulkan = true;
}

std::string ToLower(const std::string& v) {
  std::string result = v;
  std::transform(result.begin(), result.end(), result.begin(),
                 [](unsigned char c) { return std::tolower(c); });
  return result;
}

bool IsLikelySoftwareRenderer(const std::string& renderer) {
  const std::string lower_renderer = ToLower(renderer);
  return lower_renderer.find("llvmpipe") != std::string::npos;
}

}  // namespace

bool ShouldEnableAcceleratedRendering(const GraphicsAvailability& availability) {
  const bool sufficient_gles2 = availability.can_init_gles2_on_egl_surfaceless &&
                                !IsLikelySoftwareRenderer(availability.gles2_renderer);
  const bool sufficient_gles3 = availability.can_init_gles3_on_egl_surfaceless &&
                                !IsLikelySoftwareRenderer(availability.gles3_renderer);
  return (sufficient_gles2 || sufficient_gles3) && availability.has_discrete_gpu;
}

void DoWithSubprocessCheck(std::string check_name,
                           std::function<void()> function) {
  LOG(INFO) << "Running " << check_name << " in subprocess...";
  pid_t pid = fork();
  if (pid == 0) {
    function();
    std::exit(0);
  }

  LOG(INFO) << "Waiting for subprocess running " << check_name << "...";

  int status;
  if (waitpid(pid, &status, 0) != pid) {
      LOG(INFO) << "Failed to wait for subprocess running " << check_name << ".";
      return;
  }
  if (WIFEXITED(status) && WEXITSTATUS(status) == 0) {
    LOG(INFO) << "Subprocess running " << check_name << " succeeded. Running in this process...";
    function();
  } else {
    LOG(INFO) << "Subprocess running " << check_name << " failed. Not running in this process.";
  }
}

// Runs GetGraphicsAvailability() inside of a subprocess first to ensure that
// GetGraphicsAvailability() can complete successfully without crashing
// assemble_cvd. Configurations such as GCE instances without a GPU but with GPU
// drivers for example have seen crashes.
GraphicsAvailability GetGraphicsAvailabilityWithSubprocessCheck() {
  GraphicsAvailability availability;

  PopulateVulkanAvailability(&availability);

  availability.vulkan_has_issue_with_precision_qualifiers_on_yuv_samplers =
    CanHandlePrecisionQualifiersOnYuvSamplers();

  /*
  DoWithSubprocessCheck("PopulateEglAndGlesAvailability",
                        [&]() {
                          PopulateEglAndGlesAvailability(&availability);
                        });
  DoWithSubprocessCheck("PopulateVulkanAvailability",
                        [&]() {
                          PopulateVulkanAvailability(&availability);
                        });
  DoWithSubprocessCheck("VulkanCanHandlePrecisionQualifiersOnYuvSamplers",
                        [&]() {
                          availability.vulkan_has_issue_with_precision_qualifiers_on_yuv_samplers =
                            CanHandlePrecisionQualifiersOnYuvSamplers();
                        });
  */

  return availability;
}

std::ostream& operator<<(std::ostream& stream,
                         const GraphicsAvailability& availability) {
  std::ios_base::fmtflags flags_backup(stream.flags());
  stream << std::boolalpha;
  stream << "Graphics Availability:\n";

  stream << "\n";
  stream << "EGL available: " << availability.has_egl << "\n";
  stream << "OpenGL ES 2 available: " << availability.has_gles2 << "\n";
  stream << "OpenGL ES 3 available: " << availability.has_gles3 << "\n";
  stream << "Vulkan lib available: " << availability.has_vulkan << "\n";

  stream << "\n";
  stream << "EGL client extensions: " << availability.egl_client_extensions
         << "\n";

  stream << "\n";
  stream << "EGL display vendor: " << availability.egl_vendor << "\n";
  stream << "EGL display version: " << availability.egl_version << "\n";
  stream << "EGL display extensions: " << availability.egl_extensions << "\n";

  stream << "GLES2 can init on surfaceless display: "
         << availability.can_init_gles2_on_egl_surfaceless << "\n";
  stream << "GLES2 vendor: " << availability.gles2_vendor << "\n";
  stream << "GLES2 version: " << availability.gles2_version << "\n";
  stream << "GLES2 renderer: " << availability.gles2_renderer << "\n";
  stream << "GLES2 extensions: " << availability.gles2_extensions << "\n";

  stream << "GLES3 can init on surfaceless display: "
         << availability.can_init_gles3_on_egl_surfaceless << "\n";
  stream << "GLES3 vendor: " << availability.gles3_vendor << "\n";
  stream << "GLES3 version: " << availability.gles3_version << "\n";
  stream << "GLES3 renderer: " << availability.gles3_renderer << "\n";
  stream << "GLES3 extensions: " << availability.gles3_extensions << "\n";

  stream << "\n";
  stream << "Vulkan discrete GPU detected: " << availability.has_discrete_gpu
         << "\n";
  if (availability.has_discrete_gpu) {
    stream << "Vulkan discrete GPU device name: "
           << availability.discrete_gpu_device_name << "\n";
    stream << "Vulkan discrete GPU device extensions: "
           << availability.discrete_gpu_device_extensions << "\n";
  }

  stream << "Vulkan has quirk with precision qualifiers on YUV samplers: "
         << availability.vulkan_has_issue_with_precision_qualifiers_on_yuv_samplers
         << "\n";

  stream << "\n";
  stream << "Accelerated rendering supported: "
         << ShouldEnableAcceleratedRendering(availability);

  stream.flags(flags_backup);
  return stream;
}

} // namespace cuttlefish
