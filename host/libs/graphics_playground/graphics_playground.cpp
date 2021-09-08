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

/*
static void EGLAPIENTRY EglDebugCallback(EGLenum,
                                         const char *,
                                         EGLint,
                                         EGLLabelKHR,
                                         EGLLabelKHR,
                                         const char *message) {
  LOG(INFO) << "EglDebugCallback message: " << message;
}
*/

static void GL_APIENTRY GlDebugCallback(GLenum,
                                        GLenum,
                                        GLuint,
                                        GLenum,
                                        GLsizei,
                                        const GLchar *message,
                                        const void *) {
  LOG(INFO) << "GlDebugCallback message: " << message;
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

    void DoExternalImageTest();

  private:
    GraphicsPlayground(Egl e, Gles g, Vk v)
      : egl(std::move(e)), gles(std::move(g)), vk(std::move(v)) {}

    void Init();

    void EglInit();

    void GlesInit();

    std::optional<GLuint> CreateShader(GLenum shader_type,
                                       const std::string& shader_source);

    std::optional<GLuint> CreateProgram(const std::string& vert_shader_source,
                                        const std::string& frag_shader_source);

    void VkInit();
    void VkDoCommandsImmediate(std::function<void(VkCommandBuffer)> func,
                               std::vector<VkSemaphore> semaphores_wait = {},
                               std::vector<VkSemaphore> semaphores_signal = {});
    uint32_t VkGetMemoryType(uint32_t memory_type_mask, VkMemoryPropertyFlags memory_properties);

    Egl egl;

    Gles gles;

    Vk vk;
    VkInstance                        vk_instance = VK_NULL_HANDLE;
    VkPhysicalDevice                  vk_physical_device = VK_NULL_HANDLE;
    VkPhysicalDeviceMemoryProperties  vk_physical_device_memory_properties;
    VkPhysicalDeviceIDProperties      vk_physical_device_id_properties;
    VkPhysicalDeviceProperties2       vk_physical_device_properties2;
    VkDevice                          vk_device = VK_NULL_HANDLE;
    VkQueue                           vk_queue = VK_NULL_HANDLE;
    uint32_t                          vk_queue_family_index = -1;
    VkCommandPool                     vk_command_pool = VK_NULL_HANDLE;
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

void GraphicsPlayground::VkDoCommandsImmediate(std::function<void(VkCommandBuffer)> func,
                                               std::vector<VkSemaphore> semaphores_wait,
                                               std::vector<VkSemaphore> semaphores_signal) {
  VkCommandBufferAllocateInfo command_buffer_allocate_info = {};
  command_buffer_allocate_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_ALLOCATE_INFO;
  command_buffer_allocate_info.level = VK_COMMAND_BUFFER_LEVEL_PRIMARY;
  command_buffer_allocate_info.commandPool = vk_command_pool;
  command_buffer_allocate_info.commandBufferCount = 1;

  VkCommandBuffer command_buffer;
  vk.vkAllocateCommandBuffers(vk_device, &command_buffer_allocate_info, &command_buffer);

  VkCommandBufferBeginInfo command_buffer_begin_info = {};
  command_buffer_begin_info.sType = VK_STRUCTURE_TYPE_COMMAND_BUFFER_BEGIN_INFO;
  command_buffer_begin_info.flags = VK_COMMAND_BUFFER_USAGE_ONE_TIME_SUBMIT_BIT;

  vk.vkBeginCommandBuffer(command_buffer, &command_buffer_begin_info);

  func(command_buffer);

  vk.vkEndCommandBuffer(command_buffer);

  VkSubmitInfo submit_info = {};
  submit_info.sType = VK_STRUCTURE_TYPE_SUBMIT_INFO;
  submit_info.commandBufferCount = 1;
  submit_info.pCommandBuffers = &command_buffer;

  if (!semaphores_wait.empty()) {
    submit_info.waitSemaphoreCount = static_cast<uint32_t>(semaphores_wait.size());
    submit_info.pWaitSemaphores = semaphores_wait.data();
  } else {
    submit_info.waitSemaphoreCount = 0;
    submit_info.pWaitSemaphores = nullptr;
  }

  if (!semaphores_signal.empty()) {
    submit_info.signalSemaphoreCount = static_cast<uint32_t>(semaphores_signal.size());
    submit_info.pSignalSemaphores = semaphores_signal.data();
  } else {
    submit_info.signalSemaphoreCount = 0;
    submit_info.pSignalSemaphores = nullptr;
  }

  vk.vkQueueSubmit(vk_queue, 1, &submit_info, VK_NULL_HANDLE);

  vk.vkQueueWaitIdle(vk_queue);

  vk.vkFreeCommandBuffers(vk_device, vk_command_pool, 1, &command_buffer);
}

void GraphicsPlayground::Init() {
  VkInit();
  EglInit();
  GlesInit();
}

void GraphicsPlayground::EglInit() {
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
}

void GraphicsPlayground::GlesInit() {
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

  gles.glEnable(GL_DEBUG_OUTPUT);
  gles.glEnable(GL_DEBUG_OUTPUT_SYNCHRONOUS);
  gles.glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_HIGH, 0, nullptr, GL_TRUE);
  gles.glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_MEDIUM, 0, nullptr, GL_TRUE);
  gles.glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_LOW, 0, nullptr, GL_TRUE);
  gles.glDebugMessageControl(GL_DONT_CARE, GL_DONT_CARE, GL_DEBUG_SEVERITY_NOTIFICATION, 0, nullptr, GL_FALSE);
  gles.glDebugMessageCallback(&GlDebugCallback, nullptr);
}

void GraphicsPlayground::VkInit() {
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
    VK_KHR_EXTERNAL_SEMAPHORE_CAPABILITIES_EXTENSION_NAME,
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
  application_info.apiVersion = VK_API_VERSION_1_1;

  VkInstanceCreateInfo instance_create_info = {};
  instance_create_info.sType = VK_STRUCTURE_TYPE_INSTANCE_CREATE_INFO;
  instance_create_info.pApplicationInfo = &application_info;
  instance_create_info.enabledLayerCount = static_cast<uint32_t>(required_instance_layers.size());
  instance_create_info.ppEnabledLayerNames = required_instance_layers.data();
  instance_create_info.enabledExtensionCount = static_cast<uint32_t>(required_instance_extensions.size());
  instance_create_info.ppEnabledExtensionNames = required_instance_extensions.data();

  vk_instance = VK_NULL_HANDLE;
  VK_ASSERT(vk.vkCreateInstance(&instance_create_info, nullptr, &vk_instance));
  vk.LoadCustomInstance(vk_instance);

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
  VK_ASSERT(vk.vkCreateDebugUtilsMessengerEXT(vk_instance, &debug_callback_create_info, nullptr, &debug_messanger));

  uint32_t num_physical_devices = 0;
  VK_ASSERT(vk.vkEnumeratePhysicalDevices(vk_instance, &num_physical_devices, nullptr));

  if (num_physical_devices == 0){
    LOG(FATAL) << "Failed to find any physical devices!";
  }

  std::vector<VkPhysicalDevice> available_physical_devices(num_physical_devices);
  VK_ASSERT(vk.vkEnumeratePhysicalDevices(vk_instance, &num_physical_devices, available_physical_devices.data()));

  LOG(INFO) << "Available physical devices:";
  for (const VkPhysicalDevice& available_physical_device : available_physical_devices) {
    VkPhysicalDeviceProperties physical_device_props;
    vk.vkGetPhysicalDeviceProperties(available_physical_device, &physical_device_props);

    VkPhysicalDeviceFeatures physical_device_features;
    vk.vkGetPhysicalDeviceFeatures(available_physical_device, &physical_device_features);

    LOG(INFO) << physical_device_props.deviceName;
  }
  LOG(INFO) << "";

  vk_physical_device = available_physical_devices[0];

  VkPhysicalDeviceProperties physical_device_props;
  vk.vkGetPhysicalDeviceProperties(vk_physical_device, &physical_device_props);
  LOG(INFO) << "Selecting physical device: ";
  LOG(INFO) << physical_device_props.deviceName;
  LOG(INFO) << "";

  uint32_t num_physical_device_extensions = 0;
  VK_ASSERT(vk.vkEnumerateDeviceExtensionProperties(vk_physical_device, nullptr, &num_physical_device_extensions, nullptr));

  std::vector<VkExtensionProperties> available_physical_device_extensions(num_physical_device_extensions);
  VK_ASSERT(vk.vkEnumerateDeviceExtensionProperties(vk_physical_device, nullptr, &num_physical_device_extensions, available_physical_device_extensions.data()));

  LOG(INFO) << "Available physical device extensions:";
  for (const VkExtensionProperties& available_physical_device_extension : available_physical_device_extensions) {
    LOG(INFO) << available_physical_device_extension.extensionName;
  }
  LOG(INFO) << "";

  vk.vkGetPhysicalDeviceMemoryProperties(vk_physical_device, &vk_physical_device_memory_properties);

  vk_physical_device_id_properties = VkPhysicalDeviceIDProperties{};
  vk_physical_device_id_properties.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_ID_PROPERTIES;

  vk_physical_device_properties2 = VkPhysicalDeviceProperties2{};
  vk_physical_device_properties2.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_PROPERTIES_2;
  vk_physical_device_properties2.pNext = &vk_physical_device_id_properties;
  vk.vkGetPhysicalDeviceProperties2(vk_physical_device, &vk_physical_device_properties2);

  uint32_t num_queue_families = 0;
  vk.vkGetPhysicalDeviceQueueFamilyProperties(vk_physical_device, &num_queue_families, nullptr);

  std::vector<VkQueueFamilyProperties> queue_families(num_queue_families);
  vk.vkGetPhysicalDeviceQueueFamilyProperties(vk_physical_device, &num_queue_families, queue_families.data());

  std::vector<const char*> required_device_extensions = {
    VK_KHR_DEDICATED_ALLOCATION_EXTENSION_NAME,
    VK_KHR_GET_MEMORY_REQUIREMENTS_2_EXTENSION_NAME,
    VK_KHR_EXTERNAL_MEMORY_EXTENSION_NAME,
    VK_KHR_EXTERNAL_MEMORY_FD_EXTENSION_NAME,
    VK_KHR_EXTERNAL_SEMAPHORE_FD_EXTENSION_NAME,
    //VK_EXT_QUEUE_FAMILY_FOREIGN_EXTENSION_NAME,
  };

  for (uint32_t i = 0; i < queue_families.size(); i++) {
    const VkQueueFamilyProperties& queue_family = queue_families[i];
    if (queue_family.queueFlags & VK_QUEUE_GRAPHICS_BIT) {
      vk_queue_family_index = i;
      break;
    }
  }

  if (vk_queue_family_index == -1) {
    LOG(FATAL) << "Failed to find graphics queue.";
  }
  LOG(INFO) << "Graphics queue family index: " << vk_queue_family_index;

  VkDeviceQueueCreateInfo queue_create_info = {};
  queue_create_info.sType = VK_STRUCTURE_TYPE_DEVICE_QUEUE_CREATE_INFO;
  queue_create_info.queueFamilyIndex = vk_queue_family_index;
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

  vk_device = VK_NULL_HANDLE;
  VK_ASSERT(vk.vkCreateDevice(vk_physical_device, &device_create_info, nullptr, &vk_device));

  vk_queue = VK_NULL_HANDLE;
  vk.vkGetDeviceQueue(vk_device, vk_queue_family_index, 0, &vk_queue);

  VkCommandPoolCreateInfo command_pool_create_info = {};
  command_pool_create_info.sType = VK_STRUCTURE_TYPE_COMMAND_POOL_CREATE_INFO;
  command_pool_create_info.queueFamilyIndex = vk_queue_family_index;
  command_pool_create_info.flags = 0;
  VK_ASSERT(vk.vkCreateCommandPool(vk_device, &command_pool_create_info, nullptr, &vk_command_pool));
}

uint32_t GraphicsPlayground::VkGetMemoryType(uint32_t memory_type_mask, VkMemoryPropertyFlags memory_properties) {
  for (uint32_t i = 0; i < vk_physical_device_memory_properties.memoryTypeCount; i++) {
    if (!(memory_type_mask & (1 << i))) {
      continue;
    }

    if ((vk_physical_device_memory_properties.memoryTypes[i].propertyFlags & memory_properties) != memory_properties) {
      continue;
    }

    return i;
  }
  LOG(FATAL) << "Failed to find memory type for image memory.";
  return -1;
}

void GraphicsPlayground::DoExternalImageTest() {
  // 1. Create Vk image
  // 2. Load icon data into Vk image
  // 3. Export Vk image memory
  // 4. Import Vk image memory into Gl texture
  // 5. glTexSubImage2D()
  // 6. Blit Gl texture
  // 7. Read blit results

  const bool image_use_optimal = true;
  const bool image_use_dedicated = false;
  const bool image_load_icon_in_vulkan_with_staging_buffer = true;
  const bool image_load_icon_in_vulkan_with_staging_image = false;
  const bool image_load_icon_in_opengl = false;
  const bool image_do_semaphore_transition = false;

  uint32_t icon_width;
  uint32_t icon_height;
  std::vector<uint8_t> icon_pixels;
  LoadRGBAFromBitmapFile("device/google/cuttlefish/host/libs/graphics_playground/data/icon_64x64.bmp", &icon_width, &icon_height, &icon_pixels);

  uint32_t image_width = icon_width;
  uint32_t image_height = icon_height;

  VkExternalMemoryImageCreateInfo external_image_create_info = {};
  external_image_create_info.sType = VK_STRUCTURE_TYPE_EXTERNAL_MEMORY_IMAGE_CREATE_INFO;
  external_image_create_info.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;

  VkImageCreateInfo image_create_info = {};
  image_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
  image_create_info.imageType = VK_IMAGE_TYPE_2D;
  image_create_info.extent.width = static_cast<uint32_t>(image_width);
  image_create_info.extent.height = static_cast<uint32_t>(image_height);
  image_create_info.extent.depth = 1;
  image_create_info.mipLevels = 1;
  image_create_info.arrayLayers = 1;
  image_create_info.format = VK_FORMAT_R8G8B8A8_UNORM;
  image_create_info.tiling = image_use_optimal ? VK_IMAGE_TILING_OPTIMAL : VK_IMAGE_TILING_LINEAR;
  image_create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
  image_create_info.usage = VK_IMAGE_USAGE_SAMPLED_BIT | VK_IMAGE_USAGE_TRANSFER_DST_BIT;
  image_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
  image_create_info.samples = VK_SAMPLE_COUNT_1_BIT;
  image_create_info.flags = 0;
  image_create_info.pNext = &external_image_create_info;

  VkImage image = VK_NULL_HANDLE;
  VK_ASSERT(vk.vkCreateImage(vk_device, &image_create_info, nullptr, &image));

  VkMemoryRequirements image_memory_requirements = {};
  vk.vkGetImageMemoryRequirements(vk_device, image, &image_memory_requirements);

  const uint32_t image_memory_type =
    VkGetMemoryType(image_memory_requirements.memoryTypeBits, VK_MEMORY_PROPERTY_DEVICE_LOCAL_BIT);

  VkMemoryDedicatedAllocateInfoKHR image_memory_dedicated_allocate_info = {};
  image_memory_dedicated_allocate_info.sType = VK_STRUCTURE_TYPE_MEMORY_DEDICATED_ALLOCATE_INFO_KHR;
  image_memory_dedicated_allocate_info.image = image;

  VkExportMemoryAllocateInfo image_memory_allocate_export_info = {};
  image_memory_allocate_export_info.sType = VK_STRUCTURE_TYPE_EXPORT_MEMORY_ALLOCATE_INFO;
  image_memory_allocate_export_info.handleTypes = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;

  if (image_use_dedicated) {
    image_memory_allocate_export_info.pNext = &image_memory_dedicated_allocate_info;
  }

  VkMemoryAllocateInfo image_memory_allocate_info = {};
  image_memory_allocate_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
  image_memory_allocate_info.allocationSize = image_memory_requirements.size;
  image_memory_allocate_info.memoryTypeIndex = image_memory_type;
  image_memory_allocate_info.pNext = &image_memory_allocate_export_info;

  VkDeviceMemory image_memory = VK_NULL_HANDLE;
  VK_ASSERT(vk.vkAllocateMemory(vk_device, &image_memory_allocate_info, nullptr, &image_memory));
  VK_ASSERT(vk.vkBindImageMemory(vk_device, image, image_memory, 0));

  #if 1
  LOG(INFO) << "Transitioning image to VK_IMAGE_LAYOUT_GENERAL";
  VkDoCommandsImmediate(
    [&](VkCommandBuffer command_buffer) {
      VkImageMemoryBarrier barrier = {};
      barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
      barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
      barrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
      barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
      barrier.image = image;
      barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
      barrier.subresourceRange.baseMipLevel = 0;
      barrier.subresourceRange.levelCount = 1;
      barrier.subresourceRange.baseArrayLayer = 0;
      barrier.subresourceRange.layerCount = 1;
      barrier.srcAccessMask = 0;
      barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
      vk.vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
    });
  #endif

  if (image_load_icon_in_vulkan_with_staging_buffer) {
    LOG(INFO) << "Transitioning image to VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL";
    VkDoCommandsImmediate(
      [&](VkCommandBuffer command_buffer) {
        VkImageMemoryBarrier barrier = {};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = VK_IMAGE_LAYOUT_GENERAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = image;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.layerCount = 1;
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vk.vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
      });

    const VkDeviceSize staging_buffer_size = image_width * image_width * 4;

    VkBufferCreateInfo staging_buffer_create_info = {};
    staging_buffer_create_info.sType = VK_STRUCTURE_TYPE_BUFFER_CREATE_INFO;
    staging_buffer_create_info.size = staging_buffer_size;
    staging_buffer_create_info.usage = VK_BUFFER_USAGE_TRANSFER_SRC_BIT;
    staging_buffer_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;

    VkBuffer staging_buffer = VK_NULL_HANDLE;
    VK_ASSERT(vk.vkCreateBuffer(vk_device, &staging_buffer_create_info, nullptr, &staging_buffer));

    VkMemoryRequirements staging_buffer_memory_requirements;
    vk.vkGetBufferMemoryRequirements(vk_device, staging_buffer, &staging_buffer_memory_requirements);

    VkMemoryAllocateInfo staging_buffer_memory_allocate_info = {};
    staging_buffer_memory_allocate_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    staging_buffer_memory_allocate_info.allocationSize = staging_buffer_size;
    staging_buffer_memory_allocate_info.memoryTypeIndex =
      VkGetMemoryType(staging_buffer_memory_requirements.memoryTypeBits,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    VkDeviceMemory staging_buffer_memory = VK_NULL_HANDLE;
    VK_ASSERT(vk.vkAllocateMemory(vk_device, &staging_buffer_memory_allocate_info, nullptr, &staging_buffer_memory));

    vk.vkBindBufferMemory(vk_device, staging_buffer, staging_buffer_memory, 0);

    LOG(INFO) << "Copying icon to staging buffer";
    void* staging_buffer_mapped = nullptr;
    VK_ASSERT(vk.vkMapMemory(vk_device, staging_buffer_memory, 0, staging_buffer_size, 0, &staging_buffer_mapped));
    memcpy(staging_buffer_mapped, icon_pixels.data(), icon_pixels.size());
    vk.vkUnmapMemory(vk_device, staging_buffer_memory);

    LOG(INFO) << "Copying icon from staging buffer to image";
    VkDoCommandsImmediate(
      [&](VkCommandBuffer command_buffer) {
        VkBufferImageCopy region = {};
        region.bufferOffset = 0;
        region.bufferRowLength = 0;
        region.bufferImageHeight = 0;
        region.imageSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        region.imageSubresource.mipLevel = 0;
        region.imageSubresource.baseArrayLayer = 0;
        region.imageSubresource.layerCount = 1;
        region.imageOffset = {0, 0, 0};
        region.imageExtent = {image_width, image_width, 1};
        vk.vkCmdCopyBufferToImage(command_buffer, staging_buffer, image, VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL, 1, &region);
      });
  } // image_load_icon_in_vulkan_with_staging_buffer

  if (image_load_icon_in_vulkan_with_staging_image) {
    VkImageCreateInfo staging_image_create_info = {};
    staging_image_create_info.sType = VK_STRUCTURE_TYPE_IMAGE_CREATE_INFO;
    staging_image_create_info.imageType = VK_IMAGE_TYPE_2D;
    staging_image_create_info.extent.width = static_cast<uint32_t>(image_width);
    staging_image_create_info.extent.height = static_cast<uint32_t>(image_height);
    staging_image_create_info.extent.depth = 1;
    staging_image_create_info.mipLevels = 1;
    staging_image_create_info.arrayLayers = 1;
    staging_image_create_info.format = VK_FORMAT_R8G8B8A8_UNORM;
    staging_image_create_info.tiling = VK_IMAGE_TILING_LINEAR;
    staging_image_create_info.initialLayout = VK_IMAGE_LAYOUT_UNDEFINED;
    staging_image_create_info.usage = VK_IMAGE_USAGE_TRANSFER_SRC_BIT;
    staging_image_create_info.sharingMode = VK_SHARING_MODE_EXCLUSIVE;
    staging_image_create_info.samples = VK_SAMPLE_COUNT_1_BIT;
    staging_image_create_info.flags = 0;

    VkImage staging_image = VK_NULL_HANDLE;
    VK_ASSERT(vk.vkCreateImage(vk_device, &staging_image_create_info, nullptr, &staging_image));

    VkMemoryRequirements staging_image_memory_requirements = {};
    vk.vkGetImageMemoryRequirements(vk_device, staging_image, &staging_image_memory_requirements);

    const uint32_t staging_image_memory_type =
      VkGetMemoryType(staging_image_memory_requirements.memoryTypeBits,
                      VK_MEMORY_PROPERTY_HOST_VISIBLE_BIT | VK_MEMORY_PROPERTY_HOST_COHERENT_BIT);

    VkMemoryAllocateInfo staging_image_memory_allocate_info = {};
    staging_image_memory_allocate_info.sType = VK_STRUCTURE_TYPE_MEMORY_ALLOCATE_INFO;
    staging_image_memory_allocate_info.allocationSize = staging_image_memory_requirements.size;
    staging_image_memory_allocate_info.memoryTypeIndex = staging_image_memory_type;

    VkDeviceMemory staging_image_memory = VK_NULL_HANDLE;
    VK_ASSERT(vk.vkAllocateMemory(vk_device, &staging_image_memory_allocate_info, nullptr, &staging_image_memory));
    VK_ASSERT(vk.vkBindImageMemory(vk_device, staging_image, staging_image_memory, 0));

    LOG(INFO) << "Transitioning staging image to VK_IMAGE_LAYOUT_GENERAL";
    VkDoCommandsImmediate(
      [&](VkCommandBuffer command_buffer) {
        VkImageMemoryBarrier barrier = {};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = VK_IMAGE_LAYOUT_UNDEFINED;
        barrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = staging_image;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.layerCount = 1;
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vk.vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
      });

    void* staging_image_mapped = nullptr;
    VK_ASSERT(vk.vkMapMemory(vk_device, staging_image_memory, 0, staging_image_memory_requirements.size, 0, &staging_image_mapped));
    memcpy(staging_image_mapped, icon_pixels.data(), icon_pixels.size());
    vk.vkUnmapMemory(vk_device, staging_image_memory);

    LOG(INFO) << "Copying from staging image to image";
    VkDoCommandsImmediate(
      [&](VkCommandBuffer command_buffer) {
        VkImageCopy copy = {};
        copy.srcSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        copy.srcSubresource.mipLevel = 0;
        copy.srcSubresource.baseArrayLayer = 0;
        copy.srcSubresource.layerCount = 1;
        copy.srcOffset = {0, 0, 0};
        copy.dstSubresource.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        copy.dstSubresource.mipLevel = 0;
        copy.dstSubresource.baseArrayLayer = 0;
        copy.dstSubresource.layerCount = 1;
        copy.dstOffset = {0, 0, 0};
        copy.extent = {image_width, image_width, 1};
        vk.vkCmdCopyImage(command_buffer, staging_image, VK_IMAGE_LAYOUT_GENERAL, image, VK_IMAGE_LAYOUT_GENERAL, 1, &copy);
      });
  } // image_load_icon_in_vulkan_with_staging_image

  if (!image_do_semaphore_transition) {
    LOG(INFO) << "Transitioning image to VK_IMAGE_LAYOUT_GENERAL";
    VkDoCommandsImmediate(
      [&](VkCommandBuffer command_buffer) {
        VkImageMemoryBarrier barrier = {};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        barrier.srcQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_IGNORED;
        barrier.image = image;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.layerCount = 1;
        barrier.srcAccessMask = 0;
        barrier.dstAccessMask = VK_ACCESS_TRANSFER_WRITE_BIT;
        vk.vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
      });
  }

  VkMemoryGetFdInfoKHR image_memory_fd_info = {};
  image_memory_fd_info.sType = VK_STRUCTURE_TYPE_MEMORY_GET_FD_INFO_KHR;
  image_memory_fd_info.memory = image_memory;
  image_memory_fd_info.handleType = VK_EXTERNAL_MEMORY_HANDLE_TYPE_OPAQUE_FD_BIT;

  int image_memory_fd = -1;
  VK_ASSERT(vk.vkGetMemoryFdKHR(vk_device, &image_memory_fd_info, &image_memory_fd));
  if (image_memory_fd == -1) {
    LOG(FATAL) << "Failed to get valid file descriptor for image memory.";
  }

  uint8_t vk_device_uuid[VK_UUID_SIZE];
  memcpy(vk_device_uuid, vk_physical_device_id_properties.deviceUUID, VK_UUID_SIZE);

  uint8_t gl_device_uuid[GL_UUID_SIZE_EXT];
  static_assert(VK_UUID_SIZE == GL_UUID_SIZE_EXT);
  gles.glGetUnsignedBytei_vEXT(GL_DEVICE_UUID_EXT, 0, gl_device_uuid);
  CHECK_GL_ERROR();

  if (memcmp(vk_device_uuid, gl_device_uuid, VK_UUID_SIZE) != 0) {
    LOG(FATAL)<< "GL and VK UUIDs do not match!";
  } else {
    LOG(INFO) << "GL and VK UUIDs match!";
  }

  LOG(INFO) << "Importing external memory texture...";
  GLuint gl_image_memory_object = -1;
  gles.glCreateMemoryObjectsEXT(1, &gl_image_memory_object);
  CHECK_GL_ERROR();

  const GLint gl_image_memory_is_dedicated = image_use_dedicated ? GL_TRUE : GL_FALSE;
  gles.glMemoryObjectParameterivEXT(gl_image_memory_object, GL_DEDICATED_MEMORY_OBJECT_EXT, &gl_image_memory_is_dedicated);
  CHECK_GL_ERROR();

  gles.glImportMemoryFdEXT(gl_image_memory_object, image_memory_requirements.size, GL_HANDLE_TYPE_OPAQUE_FD_EXT, image_memory_fd);
  CHECK_GL_ERROR();

  GLuint gl_image_texture = -1;
  gles.glGenTextures(1, &gl_image_texture);
  gles.glBindTexture(GL_TEXTURE_2D, gl_image_texture);

  const GLint gl_image_memory_tiling = image_use_optimal ? GL_OPTIMAL_TILING_EXT : GL_LINEAR_TILING_EXT;
  gles.glTexParameteriv(GL_TEXTURE_2D, GL_TEXTURE_TILING_EXT, &gl_image_memory_tiling);
  CHECK_GL_ERROR();

  gles.glTexStorageMem2DEXT(GL_TEXTURE_2D, 1, GL_RGBA8, image_width, image_height, gl_image_memory_object, 0);
  CHECK_GL_ERROR();

  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);
  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_CLAMP_TO_EDGE);
  gles.glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_CLAMP_TO_EDGE);
  CHECK_GL_ERROR();

  if (image_do_semaphore_transition) {
    VkPhysicalDeviceExternalSemaphoreInfo external_semaphore_info = {};
    external_semaphore_info.sType = VK_STRUCTURE_TYPE_PHYSICAL_DEVICE_EXTERNAL_SEMAPHORE_INFO;
    external_semaphore_info.handleType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT;

    VkExternalSemaphoreProperties external_semaphore_properties = {};
    external_semaphore_properties.sType = VK_STRUCTURE_TYPE_EXTERNAL_SEMAPHORE_PROPERTIES;
    vk.vkGetPhysicalDeviceExternalSemaphoreProperties(vk_physical_device, &external_semaphore_info, &external_semaphore_properties);
    if ((external_semaphore_properties.externalSemaphoreFeatures & VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) != VK_EXTERNAL_SEMAPHORE_FEATURE_EXPORTABLE_BIT) {
      LOG(FATAL) << "External semaphore not exportable.";
    }

    VkExportSemaphoreCreateInfo export_semaphore_create_info = {};
    export_semaphore_create_info.sType = VK_STRUCTURE_TYPE_EXPORT_SEMAPHORE_CREATE_INFO;
    export_semaphore_create_info.handleTypes = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT;

    VkSemaphoreCreateInfo semaphore_create_info = {};
    semaphore_create_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_CREATE_INFO;
    semaphore_create_info.pNext = &export_semaphore_create_info;

    VkSemaphore acquire_semaphore = VK_NULL_HANDLE;
    VK_ASSERT(vk.vkCreateSemaphore(vk_device, &semaphore_create_info, nullptr, &acquire_semaphore));

    VkSemaphoreGetFdInfoKHR acquire_semaphore_get_fd_info = {};
    acquire_semaphore_get_fd_info.sType = VK_STRUCTURE_TYPE_SEMAPHORE_GET_FD_INFO_KHR;
    acquire_semaphore_get_fd_info.semaphore = acquire_semaphore;
    acquire_semaphore_get_fd_info.handleType = VK_EXTERNAL_SEMAPHORE_HANDLE_TYPE_OPAQUE_FD_BIT;

    int acquire_semaphore_fd = -1;
    VK_ASSERT(vk.vkGetSemaphoreFdKHR(vk_device, &acquire_semaphore_get_fd_info, &acquire_semaphore_fd));
    if (acquire_semaphore_fd < 0) {
      LOG(FATAL) << "Bad acquire semaphore fd?";
    }

    LOG(INFO) << "Exporting and transitioning image to VK_IMAGE_LAYOUT_GENERAL...";
    VkDoCommandsImmediate(
      [&](VkCommandBuffer command_buffer) {
        VkImageMemoryBarrier barrier = {};
        barrier.sType = VK_STRUCTURE_TYPE_IMAGE_MEMORY_BARRIER;
        barrier.oldLayout = VK_IMAGE_LAYOUT_TRANSFER_DST_OPTIMAL;
        barrier.newLayout = VK_IMAGE_LAYOUT_GENERAL;
        barrier.srcQueueFamilyIndex = vk_queue_family_index;
        barrier.dstQueueFamilyIndex = VK_QUEUE_FAMILY_EXTERNAL;
        barrier.image = image;
        barrier.subresourceRange.aspectMask = VK_IMAGE_ASPECT_COLOR_BIT;
        barrier.subresourceRange.baseMipLevel = 0;
        barrier.subresourceRange.levelCount = 1;
        barrier.subresourceRange.baseArrayLayer = 0;
        barrier.subresourceRange.layerCount = 1;
        barrier.srcAccessMask = VK_ACCESS_MEMORY_WRITE_BIT;
        barrier.dstAccessMask = VK_ACCESS_MEMORY_READ_BIT | VK_ACCESS_MEMORY_WRITE_BIT;
        vk.vkCmdPipelineBarrier(command_buffer, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, VK_PIPELINE_STAGE_ALL_COMMANDS_BIT, 0, 0, nullptr, 0, nullptr, 1, &barrier);
      },
      /*semaphores_wait=*/{},
      /*semaphores_signal=*/{acquire_semaphore});

    LOG(INFO) << "Importing acquire semaphore...";
    GLuint acquire_semaphore_gl = -1;
    gles.glGenSemaphoresEXT(1, &acquire_semaphore_gl);
    gles.glImportSemaphoreFdEXT(acquire_semaphore_gl, GL_HANDLE_TYPE_OPAQUE_FD_EXT, acquire_semaphore_fd);
    CHECK_GL_ERROR();

    LOG(INFO) << "Inserting wait on acquire semaphore into GL command stream...";
    const GLuint barrier_textures[] = { gl_image_texture };
    const GLenum barrier_textures_src_layouts[] = { GL_LAYOUT_GENERAL_EXT };
    constexpr uint32_t barrier_textures_count = std::extent<decltype(barrier_textures)>();
    gles.glWaitSemaphoreEXT(acquire_semaphore_gl, 0, nullptr, barrier_textures_count, barrier_textures, barrier_textures_src_layouts);
    CHECK_GL_ERROR();
  } // image_do_semaphore_transition

  if (image_load_icon_in_opengl) {
    gles.glBindTexture(GL_TEXTURE_2D, gl_image_texture);
    gles.glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, image_width, image_height, GL_RGBA, GL_UNSIGNED_BYTE, icon_pixels.data());
    gles.glFinish();
    CHECK_GL_ERROR();
  }


  #if 0 // load all white pixels for debug
  LOG(INFO) << "Uploading white pixels to image texture...";
  std::vector<uint8_t> white_pixels(image_width * image_height * 4, 0xFF);
  gles.glBindTexture(GL_TEXTURE_2D, gl_image_texture);
  gles.glTexSubImage2D(GL_TEXTURE_2D, 0, 0, 0, image_width, image_height, GL_RGBA, GL_UNSIGNED_BYTE, white_pixels.data());
  gles.glFinish();
  CHECK_GL_ERROR();
  #endif

  LOG(INFO) << "Setting up blit stuff...";
  const std::string blit_vert_shader = R"(#version 300 es
      precision highp float;
      layout (location = 0) in vec2 a_pos;
      out vec2 v_texcoord;
      void main() {
          gl_Position = vec4((a_pos.xy) * 2.0 - 1.0, 0.0, 1.0);
          v_texcoord = vec2(a_pos);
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
  gles.glBindBuffer(GL_ARRAY_BUFFER, gl_blit_vbo);
  gles.glVertexAttribPointer(0, 2, GL_FLOAT, GL_FALSE, 2 * sizeof(float), 0);
  gles.glEnableVertexAttribArray(0);

  GLuint gl_blit_framebuffer = -1;
  gles.glGenFramebuffers(1, &gl_blit_framebuffer);

  gles.glFinish();
  CHECK_GL_ERROR();

  LOG(INFO) << "Blitting image texture to default framebuffer...";
  gles.glViewport(0, 0, image_width, image_height);
  gles.glClearColor(0.0f, 0.0f, 1.0f, 1.0f);
  gles.glClear(GL_COLOR_BUFFER_BIT);
  gles.glUseProgram(gl_blit_program);
  gles.glBindTexture(GL_TEXTURE_2D, gl_image_texture);
  gles.glUniform1i(0, 0);
  gles.glBindVertexArray(gl_blit_vao);
  gles.glDrawArrays(GL_TRIANGLES, 0, 6);
  CHECK_GL_ERROR();

  LOG(INFO) << "Reading pixels from default framebuffer...";
  std::vector<uint8_t> found_pixels(image_width * image_height * 4, 0);
  gles.glPixelStorei(GL_PACK_ALIGNMENT, 1);
  gles.glReadPixels(0, 0, image_width, image_height, GL_RGBA, GL_UNSIGNED_BYTE, found_pixels.data());
  CHECK_GL_ERROR();
  SaveRGBAToBitmapFile(image_width, image_height, found_pixels.data(), "device/google/cuttlefish/host/libs/graphics_playground/data/external_memory_blit_output.bmp");

  LOG(INFO) << "Ready for test!";
}

}  // namespace cuttlefish

int main(int argc, char* argv[]) {
  ::android::base::InitLogging(argv, android::base::StdioLogger);
  ::android::base::SetMinimumLogSeverity(android::base::VERBOSE);
  ::gflags::ParseCommandLineFlags(&argc, &argv, true);

  auto playground = cuttlefish::GraphicsPlayground::Create();
  if (!playground) {
    LOG(FATAL) << "Failed to setup GraphicsPlayground.";
  }

  playground->DoExternalImageTest();
}