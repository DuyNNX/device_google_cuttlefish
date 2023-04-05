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

#include "host/libs/graphics_detector/graphics_configuration.h"

#include <ostream>

#include <android-base/strings.h>

#include "host/libs/config/cuttlefish_config.h"

namespace cuttlefish {
namespace {

struct AngleFeatures {
  // Prefer linear filtering for YUV AHBs to pass
  // android.media.decoder.cts.DecodeAccuracyTest.
  bool prefer_linear_filtering_for_yuv = true;

  // Map unspecified color spaces to PASS_THROUGH to pass
  // android.media.codec.cts.DecodeEditEncodeTest and
  // android.media.codec.cts.EncodeDecodeTest.
  bool map_unspecified_color_space_to_pass_through = true;

  // b/264575911: Nvidia seems to have issues with YUV samplers with
  // 'lowp' and 'mediump' precision qualifiers.
  bool ignore_precision_qualifiers = false;
};

std::ostream& operator<<(std::ostream& stream, const AngleFeatures& features) {
  std::ios_base::fmtflags flags_backup(stream.flags());
  stream << std::boolalpha;
  stream << "ANGLE features: "
         << "\n";
  stream << " - prefer_linear_filtering_for_yuv: "
         << features.prefer_linear_filtering_for_yuv << "\n";
  stream << " - map_unspecified_color_space_to_pass_through: "
         << features.map_unspecified_color_space_to_pass_through << "\n";
  stream << " - ignore_precision_qualifiers: "
         << features.ignore_precision_qualifiers << "\n";
  stream.flags(flags_backup);
  return stream;
}

AngleFeatures GetNeededAngleFeaturesBasedOnQuirks(
    const RenderingMode mode, const GraphicsAvailability& availability) {
  AngleFeatures features = {};
  switch (mode) {
    case RenderingMode::kGfxstream:
      break;
    case RenderingMode::kGfxstreamGuestAngle: {
      if (availability
              .vulkan_has_issue_with_precision_qualifiers_on_yuv_samplers) {
        features.ignore_precision_qualifiers = true;
      }
      break;
    }
    case RenderingMode::kGuestSwiftShader:
    case RenderingMode::kVirglRenderer:
    case RenderingMode::kNone:
      break;
  }
  return features;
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

Result<RenderingMode> GetRenderingMode(const std::string& mode) {
  if (mode == std::string(kGpuModeDrmVirgl)) {
    return RenderingMode::kVirglRenderer;
  }
  if (mode == std::string(kGpuModeGfxstream)) {
    return RenderingMode::kGfxstream;
  }
  if (mode == std::string(kGpuModeGfxstreamGuestAngle)) {
    return RenderingMode::kGfxstreamGuestAngle;
  }
  if (mode == std::string(kGpuModeGuestSwiftshader)) {
    return RenderingMode::kGuestSwiftShader;
  }
  if (mode == std::string(kGpuModeNone)) {
    return RenderingMode::kNone;
  }
  return CF_ERR("Unsupported rendering mode: " << mode);
}

Result<AngleFeatureOverrides> GetNeededAngleFeatures(
    const RenderingMode mode, const GraphicsAvailability& availability) {
  const AngleFeatures features =
      GetNeededAngleFeaturesBasedOnQuirks(mode, availability);
  LOG(DEBUG) << features;

  std::vector<std::string> enable_feature_strings;
  std::vector<std::string> disable_feature_strings;
  if (features.prefer_linear_filtering_for_yuv) {
    enable_feature_strings.push_back("preferLinearFilterForYUV");
  }
  if (features.map_unspecified_color_space_to_pass_through) {
    enable_feature_strings.push_back("mapUnspecifiedColorSpaceToPassThrough");
  }
  if (features.ignore_precision_qualifiers) {
    disable_feature_strings.push_back("enablePrecisionQualifiers");
  }

  return AngleFeatureOverrides{
      .angle_feature_overrides_enabled =
          android::base::Join(enable_feature_strings, ':'),
      .angle_feature_overrides_disabled =
          android::base::Join(disable_feature_strings, ':'),
  };
}

namespace {

void CheckCommonGlRequirements(const GraphicsAvailability& availability,
                               std::vector<std::string>* missing_requirements) {
  if (!availability.has_egl) {
    missing_requirements->push_back("Failed to load libEGL. ");
  } else if (!availability.can_init_gles2_on_egl_surfaceless &&
             !availability.can_init_gles3_on_egl_surfaceless) {
    missing_requirements->push_back(
        "Failed to create GLES context: Are you running on a very old GPU?");
  } else if ((availability.can_init_gles2_on_egl_surfaceless &&
              IsLikelySoftwareRenderer(availability.gles2_renderer)) ||
             (availability.can_init_gles3_on_egl_surfaceless &&
              IsLikelySoftwareRenderer(availability.gles3_renderer))) {
    missing_requirements->push_back(
        "Running with a software renderer is not recommended.");
  }
}

void CheckCommonVkRequirements(const GraphicsAvailability& availability,
                               std::vector<std::string>* missing_requirements) {
  if (!availability.has_vulkan) {
    missing_requirements->push_back(
        "Failed to load Vulkan: Are you running on a machine without a GPU or "
        "is your GPU driver not installed?");
  } else if (!availability.has_discrete_gpu) {
    missing_requirements->push_back(
        "Running with a software renderer is not recommended.");
  }
}

}  // namespace

bool HasRequirementsForRenderingMode(const RenderingMode& mode,
                                     const GraphicsAvailability& availability,
                                     std::string* missing_requirements) {
  std::vector<std::string> missing_requirements_parts;
  switch (mode) {
    case RenderingMode::kGfxstream: {
      CheckCommonGlRequirements(availability, &missing_requirements_parts);
      CheckCommonVkRequirements(availability, &missing_requirements_parts);
      break;
    }
    case RenderingMode::kGfxstreamGuestAngle: {
      CheckCommonVkRequirements(availability, &missing_requirements_parts);
      break;
    }
    case RenderingMode::kGuestSwiftShader: {
      // No requirements.
      break;
    }
    case RenderingMode::kVirglRenderer: {
      CheckCommonGlRequirements(availability, &missing_requirements_parts);
      break;
    }
    case RenderingMode::kNone: {
      // No requirements.
      break;
    }
  }
  if (missing_requirements_parts.empty()) {
    return true;
  } else {
    *missing_requirements =
        android::base::Join(missing_requirements_parts, " ");
    return false;
  }
}

}  // namespace cuttlefish