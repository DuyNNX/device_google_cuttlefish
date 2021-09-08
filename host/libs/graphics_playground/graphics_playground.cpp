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

#include <cctype>
#include <ctime>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <optional>
#include <ostream>
#include <sstream>
#include <string>
#include <thread>
#include <vector>

#include <android-base/logging.h>
#include <android-base/strings.h>
#include <gflags/gflags.h>

#include "host/libs/graphics_playground/egl.h"
#include "host/libs/graphics_playground/gles.h"
#include "host/libs/graphics_playground/img.h"
#include "host/libs/graphics_playground/vk.h"

namespace cuttlefish {
namespace {

constexpr const bool kEnableValidationLayers = true;

static VKAPI_ATTR VkBool32 VKAPI_CALL VulkanDebugCallback(
    VkDebugUtilsMessageSeverityFlagBitsEXT,
    VkDebugUtilsMessageTypeFlagsEXT,
    const VkDebugUtilsMessengerCallbackDataEXT* pCallbackData,
    void*) {
  LOG(INFO) << pCallbackData->pMessage;
  return VK_FALSE;
}

#define VK_ASSERT(x) \
  do { \
    if (VkResult result = (x); result != VK_SUCCESS) { \
      LOG(FATAL) << __FILE__ << ":" << __LINE__ << ":" << __PRETTY_FUNCTION__ << ": " << #x << " returned " << result; \
    } \
  } while(0);

#define CHECK_GL_ERROR() \
  do { \
    if (GLenum error = gles.glGetError(); error != GL_NO_ERROR) { \
      LOG(ERROR) << __FILE__ << ":" << __LINE__ << ":" << __PRETTY_FUNCTION__ << " found error: " << error; \
    } \
  } while(0);

}  // namespace

class GraphicsPlayground {
  public:
    static std::optional<GraphicsPlayground> Create();

    GraphicsPlayground(const GraphicsPlayground&) = delete;
    GraphicsPlayground& operator=(const GraphicsPlayground&) = delete;

    GraphicsPlayground(GraphicsPlayground&&) = default;
    GraphicsPlayground& operator=(GraphicsPlayground&&) = default;

  private:
    GraphicsPlayground(Egl e, Gles g, Vk v)
      : egl(std::move(e)), gles(std::move(g)), vk(std::move(v)) {}

    void Init();

    std::optional<GLuint> CreateShader(GLenum shader_type,
                                       const std::string& shader_source);

    std::optional<GLuint> CreateProgram(const std::string& vert_shader_source,
                                        const std::string& frag_shader_source);

    Egl egl;
    Gles gles;
    Vk vk;
};


/*static*/
std::optional<GraphicsPlayground> GraphicsPlayground::Create() {
  auto vk_opt = Vk::Load();
  if (!vk_opt) {
    LOG(ERROR) << "Failed to load VK";
    return std::nullopt;
  }
  auto& vk = *vk_opt;

  auto egl_opt = Egl::Load();
  if (!egl_opt) {
    LOG(ERROR) << "Failed to load EGL";
    return std::nullopt;
  }
  auto& egl = *egl_opt;

  auto gles_opt = Gles::LoadFromEgl(&egl);
  if (!gles_opt) {
    LOG(ERROR) << "Failed to load GLES";
    return std::nullopt;
  }
  auto& gles = *gles_opt;

  GraphicsPlayground gp(std::move(egl), std::move(gles), std::move(vk));
  gp.Init();
  return std::move(gp);
}

std::optional<GLuint> GraphicsPlayground::CreateShader(GLenum shader_type,
                                                       const std::string& shader_source) {
  GLuint shader = gles.glCreateShader(shader_type);

  const char* const shader_source_cstr = shader_source.c_str();
  gles.glShaderSource(shader, 1, &shader_source_cstr, nullptr);
  gles.glCompileShader(shader);

  GLint status;
  gles.glGetShaderiv(shader, GL_COMPILE_STATUS, &status);

  if (status != GL_TRUE) {
      GLsizei log_length = 0;
      gles.glGetShaderiv(shader, GL_INFO_LOG_LENGTH, &log_length);

      std::vector<char> log(log_length + 1, 0);
      gles.glGetShaderInfoLog(shader, log_length, nullptr, log.data());
      LOG(ERROR) << "Failed to compile shader: " << log.data();

      gles.glDeleteShader(shader);
      return std::nullopt;
  }

  return shader;
}

std::optional<GLuint> GraphicsPlayground::CreateProgram(const std::string& vert_shader_source,
                                                        const std::string& frag_shader_source) {
  auto vert_shader_opt = CreateShader(GL_VERTEX_SHADER, vert_shader_source);
  if (!vert_shader_opt) {
    LOG(ERROR) << "Failed to create vert shader.";
    return std::nullopt;
  }
  auto vert_shader = *vert_shader_opt;

  auto frag_shader_opt = CreateShader(GL_FRAGMENT_SHADER, frag_shader_source);
  if (!frag_shader_opt) {
    LOG(ERROR) << "Failed to create frag shader.";
    return std::nullopt;
  }
  auto frag_shader = *frag_shader_opt;

  GLuint program = gles.glCreateProgram();
  gles.glAttachShader(program, vert_shader);
  gles.glAttachShader(program, frag_shader);
  gles.glLinkProgram(program);

  GLint status;
  gles.glGetProgramiv(program, GL_LINK_STATUS, &status);

  if (status != GL_TRUE) {
      GLsizei log_length = 0;
      gles.glGetProgramiv(program, GL_INFO_LOG_LENGTH, &log_length);

      std::vector<char> log(log_length + 1, 0);
      gles.glGetProgramInfoLog(program, log_length, nullptr, log.data());
      LOG(ERROR) << "Failed to link program: " << log.data();

      gles.glDeleteProgram(program);
      return std::nullopt;
  }

  gles.glDeleteShader(vert_shader);
  gles.glDeleteShader(frag_shader);

  return program;
}

void GraphicsPlayground::Init() {
  uint32_t num_instance_layers = 0;
  vk.vkEnumerateInstanceLayerProperties(&num_instance_layers, nullptr);

  std::vector<VkLayerProperties> instance_layers(num_instance_layers);
  vk.vkEnumerateInstanceLayerProperties(&num_instance_layers, instance_layers.data());

  std::vector<const char*> required_instance_layers;
  if (kEnableValidationLayers) {
    required_instance_layers.push_back("VK_LAYER_KHRONOS_validation");
  }

  LOG(INFO) << "Available instance layers:";
  for (const VkLayerProperties& instance_layer : instance_layers) {
    LOG(INFO) << instance_layer.layerName;
  }
  LOG(INFO) << "";

  uint32_t num_instance_extensions = 0;
  vk.vkEnumerateInstanceExtensionProperties(nullptr, &num_instance_extensions, nullptr);

  std::vector<VkExtensionProperties> instance_extensions(num_instance_extensions);
  vk.vkEnumerateInstanceExtensionProperties(nullptr, &num_instance_extensions, instance_extensions.data());

  LOG(INFO) << "Available instance extensions:";
  for (const VkExtensionProperties& instance_extension : instance_extensions) {
    LOG(INFO) << instance_extension.extensionName;
  }
  LOG(INFO) << "";

  std::vector<const char*> required_instance_extensions = {
    VK_KHR_EXTERNAL_MEMORY_CAPABILITIES_EXTENSION_NAME,
    VK_KHR_GET_PHYSICAL_DEVICE_PROPERTIES_2_EXTENSION_NAME,
  };
  if (kEnableValidationLayers) {
    required_instance_extensions.push_back(VK_EXT_DEBUG_UTILS_EXTENSION_NAME);
  }

  VkApplicationInfo application_info = {};
  application_info.sType = VK_STRUCTURE_TYPE_APPLICATION_INFO;
  application_info.pApplicationName = "Blah";
  application_info.applicationVersion = VK_MAKE_VERSION(1, 0, 0);
  application_info.pEngineName = "Blah";
  application_info.engineVersion = VK_MAKE_VERSION(1, 0, 0);
  application_info.apiVersion = VK_API_VERSION_1_0;

  VkInstanceCreateInfo instance_create_info = {};
  instance_create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  instance_create_info.pApplicationInfo = &application_info;
  instance_create_info.enabledLayerCount = static_cast<uint32_t>(required_instance_layers.size());
  instance_create_info.ppEnabledLayerNames = required_instance_layers.data();
  instance_create_info.enabledExtensionCount = static_cast<uint32_t>(required_instance_extensions.size());
  instance_create_info.ppEnabledExtensionNames = required_instance_extensions.data();

  VkInstance instance = VK_NULL_HANDLE;
  VK_ASSERT(vk.vkCreateInstance(&instance_create_info, nullptr, &instance));

  vk.LoadCustomInstance(instance);

  VkDebugUtilsMessengerCreateInfoEXT debug_callback_create_info = {};
  debug_callback_create_info.sType = VK_STRUCTURE_TYPE_DEBUG_UTILS_MESSENGER_CREATE_INFO_EXT;
  debug_callback_create_info.messageSeverity =
    //VK_DEBUG_UTILS_MESSAGE_SEVERITY_VERBOSE_BIT_EXT |
    VK_DEBUG_UTILS_MESSAGE_SEVERITY_WARNING_BIT_EXT |
    VK_DEBUG_UTILS_MESSAGE_SEVERITY_ERROR_BIT_EXT;
  debug_callback_create_info.messageType =
    VK_DEBUG_UTILS_MESSAGE_TYPE_GENERAL_BIT_EXT |
    VK_DEBUG_UTILS_MESSAGE_TYPE_VALIDATION_BIT_EXT |
    VK_DEBUG_UTILS_MESSAGE_TYPE_PERFORMANCE_BIT_EXT;
  debug_callback_create_info.pfnUserCallback = VulkanDebugCallback;
  debug_callback_create_info.pUserData = nullptr;

  VkDebugUtilsMessengerEXT debug_messanger = VK_NULL_HANDLE;
  VK_ASSERT(vk.vkCreateDebugUtilsMessengerEXT(instance, &debug_callback_create_info, nullptr, &debug_messanger));

  uint32_t num_physical_devices = 0;
  VK_ASSERT(vk.vkEnumeratePhysicalDevices(instance, &num_physical_devices, nullptr));

  if (num_physical_devices == 0){
    LOG(FATAL) << "Failed to find any physical devices!";
  }

  std::vector<VkPhysicalDevice> available_physical_devices(num_physical_devices);
  VK_ASSERT(vk.vkEnumeratePhysicalDevices(instance, &num_physical_devices, available_physical_devices.data()));

  LOG(INFO) << "Available physical devices:";
  for (const VkPhysicalDevice& available_physical_device : available_physical_devices) {
    VkPhysicalDeviceProperties physical_device_props;
    vk.vkGetPhysicalDeviceProperties(available_physical_device, &physical_device_props);

    VkPhysicalDeviceFeatures physical_device_features;
    vk.vkGetPhysicalDeviceFeatures(available_physical_device, &physical_device_features);

    LOG(INFO) << physical_device_props.deviceName;
  }
  LOG(INFO) << "";

  VkPhysicalDevice physical_device = available_physical_devices[0];

  VkPhysicalDeviceProperties physical_device_props;
  vk.vkGetPhysicalDeviceProperties(physical_device, &physical_device_props);
  LOG(INFO) << "Selecting physical device: " << physical_device_props.deviceName;

  uint32_t num_physical_device_extensions = 0;
  VK_ASSERT(vk.vkEnumerateDeviceExtensionProperties(physical_device, nullptr, &num_physical_device_extensions, nullptr));

  std::vector<VkExtensionProperties> available_physical_device_extensions(num_physical_device_extensions);
  VK_ASSERT(vk.vkEnumerateDeviceExtensionProperties(physical_device, nullptr, &num_physical_device_extensions, available_physical_device_extensions.data()));

  LOG(INFO) << "Available physical device extensions:";
  for (const VkExtensionProperties& available_physical_device_extension : available_physical_device_extensions) {
    LOG(INFO) << available_physical_device_extension.extensionName;
  }
  LOG(INFO) << "";

  VkPhysicalDeviceMemoryProperties physical_device_memory_properties;
  vk.vkGetPhysicalDeviceMemoryProperties(physical_device, &physical_device_memory_properties);

  uint32_t num_queue_families = 0;
  vk.vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &num_queue_families, nullptr);

  std::vector<VkQueueFamilyProperties> queue_families(num_queue_families);
  vk.vkGetPhysicalDeviceQueueFamilyProperties(physical_device, &num_queue_families, queue_families.data());

  std::vector<const char*> required_device_extensions = {
    VK_KHR_DEDICATED_ALLOCATION_EXTENSION_NAME,
    VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME,
    VK_KHR_EXTERNAL_MEMORY_EXTENSION_NAME,
    VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME,
  };

  uint32_t queue_family_index = -1;
  for (uint32_t i = 0; i < queue_families.size(); i++) {
    const VkQueueFamilyProperties& queue_family = queue_families[i];
    if (queue_family.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      queue_family_index = i;
      break;
    }
  }

  if (queue_family_index == -1) {
    LOG(FATAL) << "Failed to find graphics queue.";
  }
  LOG(INFO) << "Graphics queue family index: " << queue_family_index;

  VkDeviceQueueCreateInfo queue_create_info = {};
  queue_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  queue_create_info.queueFamilyIndex = queue_family_index;
  queue_create_info.queueCount = 1;
  float queue_priority = 1.0f;
  queue_create_info.pQueuePriorities = &queue_priority;

  VkPhysicalDeviceFeatures device_features = {};

  VkDeviceCreateInfo device_create_info = {};
  device_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_CREATE_INFO;
  device_create_info.pQueueCreateInfos = &queue_create_info;
  device_create_info.queueCreateInfoCount = 1;
  device_create_info.enabledLayerCount = static_cast<uint32_t>(required_instance_layers.size());
  device_create_info.ppEnabledLayerNames = required_instance_layers.data();
  device_create_info.enabledExtensionCount = static_cast<uint32_t>(required_device_extensions.size());
  device_create_info.ppEnabledExtensionNames = required_device_extensions.data();
  device_create_info.pEnabledFeatures = &device_features;

  VkDevice device = VK_NULL_HANDLE;
  VK_ASSERT(vk.vkCreateDevice(physical_device, &device_create_info, nullptr, &device));

  uint32_t image_width = 64;
  uint32_t image_height = 64;

  VkImageCreateInfo image_create_info = {};
  image_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  image_create_info.imageType = VK_IMAGE_TYPE_2D;
  image_create_info.extent.width = static_cast<uint32_t>(image_width);
  image_create_info.extent.height = static_cast<uint32_t>(image_height);
  image_create_info.extent.depth = 1;
  image_create_info.mipLevels = 1;
  image_create_info.arrayLayers = 1;
  image_create_info.format = VK_FORMAT_R8G8B8A8_UNORM;
  image_create_info.tiling = VK_IMAGE_TILING_OPTIMAL;
  image_create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  image_create_info.usage = VK_IMAGE_USAGE_COLOR_ATTACHMENT_BIT | VK_IMAGE_USAGE_SAMPLED_BIT;
  image_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  image_create_info.samples = VK_SAMPLE_COUNT_1_BIT;
  image_create_info.flags = 0;

  VkImage image = VK_NULL_HANDLE;
  VK_ASSERT(vk.vkCreateImage(device, &image_create_info, nullptr, &image));

  VkMemoryRequirements image_memory_requirements = {};
  vk.vkGetImageMemoryRequirements(device, image, &image_memory_requirements);

  const uint32_t image_memory_type_mask = image_memory_requirements.memoryTypeBits;
  const VkMemoryPropertyFlags image_memory_properties = VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT;

  uint32_t image_memory_type = -1;
  for (uint32_t i = 0; i < physical_device_memory_properties.memoryTypeCount; i++) {
    if (!(image_memory_type_mask & (1 << i))) {
      continue;
    }

    if ((physical_device_memory_properties.memoryTypes[i].propertyFlags & image_memory_properties) != image_memory_properties) {
      continue;
    }

    image_memory_type = i;
    break;
  }
  if (image_memory_type == -1) {
    LOG(FATAL) << "Failed to find memory type for image memory.";
  }

  VkExportMemoryAllocateInfo image_memory_allocate_export_info = {};
  image_memory_allocate_export_info.sType = VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO;
  image_memory_allocate_export_info.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;

  VkMemoryAllocateInfo image_memory_allocate_info = {};
  image_memory_allocate_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  image_memory_allocate_info.allocationSize = image_memory_requirements.size;
  image_memory_allocate_info.memoryTypeIndex = image_memory_type;
  image_memory_allocate_info.pNext = &image_memory_allocate_export_info;

  VkDeviceMemory image_memory = VK_NULL_HANDLE;
  VK_ASSERT(vk.vkAllocateMemory(device, &image_memory_allocate_info, nullptr, &image_memory));

  VkMemoryGetFdInfoKHR image_memory_fd_info = {};
  image_memory_fd_info.sType = VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR;
  image_memory_fd_info.memory = image_memory;
  image_memory_fd_info.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;

  int image_memory_fd = -1;
  VK_ASSERT(vk.vkGetMemoryFdKHR(device, &image_memory_fd_info, &image_memory_fd));
  if (image_memory_fd == -1) {
    LOG(FATAL) << "Failed to get valid file descriptor for image memory.";
  }

  EGLDisplay display = egl.eglGetDisplay(EGL_DEFAULT_DISPLAY);
  if (display == EGL_NO_DISPLAY) {
    LOG(FATAL) << "Failed to get default display";
  }

  EGLint client_version_major = 0;
  EGLint client_version_minor = 0;
  if (egl.eglInitialize(display, &client_version_major,
                        &client_version_minor) != EGL_TRUE) {
    LOG(FATAL) << "Failed to initialize display.";
    return;
  }
  LOG(INFO) << "Found EGL client version " << client_version_major << "."
               << client_version_minor;

  const std::string vendor_string = egl.eglQueryString(display, EGL_VENDOR);
  if (vendor_string.empty()) {
    LOG(FATAL) << "Failed to query vendor.";
    return;
  }
  LOG(INFO) << "Found EGL vendor: " << vendor_string;

  const std::string extensions_string =
      egl.eglQueryString(display, EGL_EXTENSIONS);
  if (extensions_string.empty()) {
    LOG(FATAL) << "Failed to query extensions.";
    return;
  }
  LOG(INFO) << "Found EGL extensions: " << extensions_string;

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
  if (egl.eglChooseConfig(display, attribs, &config, 1, &num_configs) !=
      EGL_TRUE) {
    LOG(FATAL) << "Failed to find matching framebuffer config.";
    return;
  }
  LOG(INFO) << "Found matching framebuffer config.";

  const EGLint pbuffer_attribs[] = {
      // clang-format off
    EGL_WIDTH,  720,
    EGL_HEIGHT, 720,
    EGL_NONE,
      // clang-format on
  };

  EGLSurface primary_surface =
      egl.eglCreatePbufferSurface(display, config, pbuffer_attribs);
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

  EGLContext primary_context =
      egl.eglCreateContext(display, config, EGL_NO_CONTEXT, context_attribs);
  if (primary_context == EGL_NO_CONTEXT) {
    LOG(FATAL) << "Failed to create EGL context.";
    return;
  }

  if (egl.eglMakeCurrent(display, primary_surface, primary_surface,
                         primary_context) == EGL_FALSE) {
    LOG(FATAL) << "Failed to make primary EGL context/surface current.";
    return;
  }

  const GLubyte* gles_vendor = gles.glGetString(GL_VENDOR);
  if (gles_vendor == nullptr) {
    LOG(FATAL) << "Failed to get GLES vendor";
    return;
  }
  LOG(INFO) << "Found GLES vendor: " << gles_vendor;

  const std::string gles_extensions_str = reinterpret_cast<const char*>(gles.glGetString(GL_EXTENSIONS));
  if (gles_extensions_str.empty()) {
    LOG(FATAL) << "Failed to get GLES extensions";
    return;
  }
  std::vector<std::string> gles_extensions = android::base::Split(gles_extensions_str, " ");
  std::sort(gles_extensions.begin(), gles_extensions.end());
  LOG(INFO) << "Found GLES extensions:";
  for (const std::string& gles_extension : gles_extensions) {
    LOG(INFO) << gles_extension;
  }
  LOG(INFO) << "";

  LOG(INFO) << "Setting up blit stuff...\n";
  const std::string blit_vert_shader = R"(#version 300 es
      precision highp float;
      layout (location = 0) in vec2 a_pos;
      out vec2 v_texcoord;
      void main() {
          gl_Position = vec4((a_pos.xy) * 2.0 - 1.0, 0.0, 1.0);
          v_texcoord = a_pos;
          v_texcoord.y = 1.0 - v_texcoord.y;
      }
  )";
  const std::string blit_frag_shader = R"(#version 300 es
      precision highp float;
      uniform sampler2D source_tex;
      in vec2 v_texcoord;
      out vec4 color;
      void main() {
        color = texture(source_tex, v_texcoord);
      }
  )";

  auto gl_blit_program_opt = CreateProgram(blit_vert_shader, blit_frag_shader);
  if (!gl_blit_program_opt) {
    LOG(FATAL) << "Failed to create blit program.";
  }
  GLuint gl_blit_program = *gl_blit_program_opt;

  GLuint gl_blit_vbo = -1;
  gles.glGenBuffers(1, &gl_blit_vbo);
  const float gl_blit_vbo_data[] = {
      0.0f, 0.0f,
      1.0f, 0.0f,
      0.0f, 1.0f,
      1.0f, 0.0f,
      1.0f, 1.0f,
      0.0f, 1.0f,
  };

  gles.glBindBuffer(GL_ARRAY_BUFFER, gl_blit_vbo);
  gles.glBufferData(GL_ARRAY_BUFFER, 12 * sizeof(float), gl_blit_vbo_data, GL_STATIC_DRAW);

  GLuint gl_blit_vao = -1;
  gles.glGenVertexArrays(1, &gl_blit_vao);
  gles.glBindVertexArray(gl_blit_vao);
  gles.glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);
  gles.glEnableVertexAttribArray(0);

  GLuint gl_blit_texture = -1;
  gles.glGenTextures(1, &gl_blit_texture);
  gles.glBindTexture(GL_TEXTURE_2D, gl_blit_texture);
  gles.glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, image_width, image_height, 0, GL_RGBA, GL_UNSIGNED_BYTE, nullptr);
  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_NEAREST);
  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_NEAREST);
  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  gles.glBindTexture(GL_TEXTURE_2D, 0);

  GLuint gl_blit_framebuffer = -1;
  gles.glGenFramebuffers(1, &gl_blit_framebuffer);

  LOG(INFO) << "Importing external memory texture...\n";

  GLuint gl_image_memory_object = -1;
  gles.glCreateMemoryObjectsEXT(1, &gl_image_memory_object);
  CHECK_GL_ERROR();

  const GLint gl_image_memory_is_dedicated = GL_FALSE;
  gles.glMemoryObjectParameterivEXT(gl_image_memory_object, GL_DEDICATED_MEMORY_OBJECT_EXT, &gl_image_memory_is_dedicated);
  CHECK_GL_ERROR();

  gles.glImportMemoryFdEXT(gl_image_memory_object, image_memory_requirements.size, GL_HANDLE_TYPE_OPAQUE_FD_EXT, image_memory_fd);
  CHECK_GL_ERROR();
  
  GLuint gl_image_texture = -1;
  gles.glGenTextures(1, &gl_image_texture);
  gles.glBindTexture(GL_TEXTURE_2D, gl_image_texture);
  gles.glTexStorageMem2DEXT(GL_TEXTURE_2D, 1, GL_RGBA8, image_width, image_height, gl_image_memory_object, 0);
  CHECK_GL_ERROR();

  //const GLint gl_image_memory_tiling = GL_OPTIMAL_TILING_EXT;
  //gles.glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_TILING_EXT, &gl_image_memory_tiling);
  CHECK_GL_ERROR();

  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  CHECK_GL_ERROR();


  LOG(INFO) << "Drawing...\n";
  gles.glViewport(0, 0, image_width, image_height);
  gles.glClearColor(1.0f, 0.0f, 0.0f, 1.0f);
  gles.glClear(GL_COLOR_BUFFER_BIT);
  CHECK_GL_ERROR();

  LOG(INFO) << "Copying to blit texture...\n";
  gles.glBindTexture(GL_TEXTURE_2D, gl_blit_texture);
  gles.glCopyTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, 0, 0, image_width, image_height);
  CHECK_GL_ERROR();

  gles.glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
  gles.glClear(GL_COLOR_BUFFER_BIT);

  LOG(INFO) << "Rendering from blit texture to external image texture...\n";

  gles.glBindFramebuffer(GL_FRAMEBUFFER, gl_blit_framebuffer);
  gles.glFramebufferTexture2D(GL_FRAMEBUFFER, GL_COLOR_ATTACHMENT0, GL_TEXTURE_2D, gl_image_texture, 0);
  if (GLenum status = gles.glCheckFramebufferStatus(GL_DRAW_FRAMEBUFFER); status != GL_FRAMEBUFFER_COMPLETE) {
    LOG(ERROR) << "Failed to setup blit framebuffer with external image.";
  }

  gles.glUseProgram(gl_blit_program);
  gles.glBindTexture(GL_TEXTURE_2D, gl_blit_texture);
  gles.glUniform1i(0, 0);
  gles.glBindVertexArray(gl_blit_vao);
  gles.glDrawArrays(GL_TRIANGLES, 0, 6);
  CHECK_GL_ERROR();

  //gles.glFinish();
  CHECK_GL_ERROR();

  std::vector<uint8_t> found_pixels(image_width * image_height * 4, 0);
  gles.glPixelStorei(GL_PACK_ALIGNMENT, 1);
  gles.glReadPixels(0, 0, image_width, image_height, GL_RGBA, GL_UNSIGNED_BYTE, found_pixels.data());
  CHECK_GL_ERROR();

  SaveRGBAToBitmapFile(image_width, image_height, found_pixels.data(), "/home/natsu/Desktop/output.bmp");

  LOG(INFO) << "Ready for test!";
}

}  // namespace cuttlefish

int main(int argc, char* argv[]) {
  ::android::base::InitLogging(argv, android::base::StdioLogger);
  ::android::base::SetMinimumLogSeverity(android::base::VERBOSE);
  ::gflags::ParseCommandLineFlags(&argc, &argv, true);
  ::cuttlefish::GraphicsPlayground::Create();
}