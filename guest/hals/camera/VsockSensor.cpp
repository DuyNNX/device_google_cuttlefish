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

//#define LOG_NDEBUG 0
//#define LOG_NNDEBUG 0
#include <cstdint>
#include "system/graphics-base-v1.1.h"
#define LOG_TAG "VsockSensor"
#define ATRACE_TAG ATRACE_TAG_CAMERA

#ifdef LOG_NNDEBUG
#define ALOGVV(...) ALOGV(__VA_ARGS__)
#else
#define ALOGVV(...) ((void)0)
#endif

#include <android/hardware/graphics/common/1.2/types.h>
#include <cutils/properties.h>
#include <libyuv.h>
#include <memory.h>
#include <system/camera_metadata.h>
#include <utils/Log.h>
#include <utils/Trace.h>

#include "CameraSensor.h"
#include "VsockSensor.h"
#include "utils/ExifUtils.h"

namespace android {

using android::google_camera_hal::ErrorCode;
using google_camera_hal::HalCameraMetadata;
using google_camera_hal::MessageType;
using google_camera_hal::NotifyMessage;

using android::hardware::graphics::common::V1_2::Dataspace;

/** Static members for the CameraSensor superclass. */
// 1 us - 30 sec
const nsecs_t CameraSensor::kSupportedExposureTimeRange[2] = {1000LL,
                                                                30000000000LL};

// ~1/30 s - 30 sec
const nsecs_t CameraSensor::kSupportedFrameDurationRange[2] = {33331760LL,
                                                                 30000000000LL};

const int32_t CameraSensor::kSupportedSensitivityRange[2] = {100, 1600};
const int32_t CameraSensor::kDefaultSensitivity = 100;  // ISO
const nsecs_t CameraSensor::kDefaultExposureTime = ms2ns(15);
const nsecs_t CameraSensor::kDefaultFrameDuration = ms2ns(33);
// Deadline within we should return the results as soon as possible to
// avoid skewing the frame cycle due to external delays.
const nsecs_t CameraSensor::kReturnResultThreshod = 3 * kDefaultFrameDuration;

// Sensor defaults
const uint8_t CameraSensor::kSupportedColorFilterArrangement =
    ANDROID_SENSOR_INFO_COLOR_FILTER_ARRANGEMENT_RGGB;
const uint32_t CameraSensor::kDefaultMaxRawValue = 4000;
const uint32_t CameraSensor::kDefaultBlackLevelPattern[4] = {1000, 1000, 1000,
                                                               1000};
// Reduce memory usage by allowing only one buffer in sensor, one in jpeg
// compressor and one pending request to avoid stalls.
const uint8_t CameraSensor::kPipelineDepth = 3;

const camera_metadata_rational CameraSensor::kDefaultColorTransform[9] = {
    {1, 1}, {0, 1}, {0, 1}, {0, 1}, {1, 1}, {0, 1}, {0, 1}, {0, 1}, {1, 1}};
const float CameraSensor::kDefaultColorCorrectionGains[4] = {1.0f, 1.0f, 1.0f,
                                                               1.0f};

const float CameraSensor::kDefaultToneMapCurveRed[4] = {.0f, .0f, 1.f, 1.f};
const float CameraSensor::kDefaultToneMapCurveGreen[4] = {.0f, .0f, 1.f, 1.f};
const float CameraSensor::kDefaultToneMapCurveBlue[4] = {.0f, .0f, 1.f, 1.f};

android_pixel_format_t CameraSensor::OverrideFormat(
    android_pixel_format_t format, DynamicRangeProfile dynamic_range_profile) {
  switch (dynamic_range_profile) {
    case ANDROID_REQUEST_AVAILABLE_DYNAMIC_RANGE_PROFILES_MAP_STANDARD:
      if (format == HAL_PIXEL_FORMAT_IMPLEMENTATION_DEFINED) {
        return HAL_PIXEL_FORMAT_YCBCR_420_888;
      }
      break;
    default:
      ALOGE("%s: Unsupported dynamic range profile 0x%x", __FUNCTION__,
            dynamic_range_profile);
  }

  return format;
}

bool CameraSensor::IsReprocessPathSupported(__unused android_pixel_format_t input_format,
                                      __unused android_pixel_format_t output_format) {
  return false;
}

bool CameraSensor::AreCharacteristicsSupported(
    const SensorCharacteristics& characteristics) {
  if ((characteristics.width == 0) || (characteristics.height == 0)) {
    ALOGE("%s: Invalid sensor size %zux%zu", __FUNCTION__,
          characteristics.width, characteristics.height);
    return false;
  }

  if ((characteristics.full_res_width == 0) ||
      (characteristics.full_res_height == 0)) {
    ALOGE("%s: Invalid sensor full res size %zux%zu", __FUNCTION__,
          characteristics.full_res_width, characteristics.full_res_height);
    return false;
  }

  if (characteristics.is_10bit_dynamic_range_capable) {
      ALOGE("%s: Vsock sensor does not support dynamic range!", __FUNCTION__);
      return false;
  }

  if ((characteristics.exposure_time_range[0] >=
       characteristics.exposure_time_range[1]) ||
      ((characteristics.exposure_time_range[0] < kSupportedExposureTimeRange[0]) ||
       (characteristics.exposure_time_range[1] >
        kSupportedExposureTimeRange[1]))) {
    ALOGE("%s: Unsupported exposure range", __FUNCTION__);
    return false;
  }

  if ((characteristics.frame_duration_range[0] >=
       characteristics.frame_duration_range[1]) ||
      ((characteristics.frame_duration_range[0] <
        kSupportedFrameDurationRange[0]) ||
       (characteristics.frame_duration_range[1] >
        kSupportedFrameDurationRange[1]))) {
    ALOGE("%s: Unsupported frame duration range", __FUNCTION__);
    return false;
  }

  if ((characteristics.sensitivity_range[0] >=
       characteristics.sensitivity_range[1]) ||
      ((characteristics.sensitivity_range[0] < kSupportedSensitivityRange[0]) ||
       (characteristics.sensitivity_range[1] > kSupportedSensitivityRange[1])) ||
      (!((kDefaultSensitivity >= characteristics.sensitivity_range[0]) &&
         (kDefaultSensitivity <= characteristics.sensitivity_range[1])))) {
    ALOGE("%s: Unsupported sensitivity range", __FUNCTION__);
    return false;
  }

  if (characteristics.color_arangement != kSupportedColorFilterArrangement) {
    ALOGE("%s: Unsupported color arrangement!", __FUNCTION__);
    return false;
  }

  for (const auto& blackLevel : characteristics.black_level_pattern) {
    if (blackLevel >= characteristics.max_raw_value) {
      ALOGE("%s: Black level matches or exceeds max RAW value!", __FUNCTION__);
      return false;
    }
  }

  if ((characteristics.frame_duration_range[0] / characteristics.height) == 0) {
    ALOGE("%s: Zero row readout time!", __FUNCTION__);
    return false;
  }

  if (characteristics.max_raw_streams > VsockSensor::kMaxRAWStreams) {
    ALOGE("%s: RAW streams maximum %u exceeds supported maximum %u",
          __FUNCTION__, characteristics.max_raw_streams, VsockSensor::kMaxRAWStreams);
    return false;
  }

  if (characteristics.max_processed_streams > VsockSensor::kMaxProcessedStreams) {
    ALOGE("%s: Processed streams maximum %u exceeds supported maximum %u",
          __FUNCTION__, characteristics.max_processed_streams,
          VsockSensor::kMaxProcessedStreams);
    return false;
  }

  if (characteristics.max_stalling_streams > VsockSensor::kMaxStallingStreams) {
    ALOGE("%s: Stalling streams maximum %u exceeds supported maximum %u",
          __FUNCTION__, characteristics.max_stalling_streams,
          VsockSensor::kMaxStallingStreams);
    return false;
  }

  if (characteristics.max_input_streams > VsockSensor::kMaxInputStreams) {
    ALOGE("%s: Input streams maximum %u exceeds supported maximum %u",
          __FUNCTION__, characteristics.max_input_streams, VsockSensor::kMaxInputStreams);
    return false;
  }

  if (characteristics.max_pipeline_depth < kPipelineDepth) {
    ALOGE("%s: Pipeline depth %d smaller than supported minimum %d",
          __FUNCTION__, characteristics.max_pipeline_depth, kPipelineDepth);
    return false;
  }

  return true;
}

bool CameraSensor::IsStreamCombinationSupported(
    uint32_t logical_id, const StreamConfiguration& config,
    StreamConfigurationMap& config_map,
    const PhysicalStreamConfigurationMap& physical_map,
    const LogicalCharacteristics& sensor_chars, __unused bool is_max_res) {
  uint32_t input_stream_count = 0;
  // Map from physical camera id to number of streams for that physical camera
  std::map<uint32_t, uint32_t> raw_stream_count;
  std::map<uint32_t, uint32_t> processed_stream_count;
  std::map<uint32_t, uint32_t> stalling_stream_count;

  // Only allow the stream configurations specified in
  // dynamicSizeStreamConfigurations.
  for (const auto& stream : config.streams) {
    bool is_dynamic_output =
        (stream.is_physical_camera_stream && stream.group_id != -1);
    if (stream.rotation != google_camera_hal::StreamRotation::kRotation0) {
      ALOGE("%s: Stream rotation: 0x%x not supported!", __FUNCTION__,
            stream.rotation);
      return false;
    }

    if (stream.stream_type == google_camera_hal::StreamType::kInput) {
      ALOGE("%s: Input streams are not supported on this device!",
            __FUNCTION__);
      return false;
    }
    if (stream.is_physical_camera_stream &&
        physical_map.find(stream.physical_camera_id) == physical_map.end()) {
      ALOGE("%s: Invalid physical camera id %d", __FUNCTION__,
            stream.physical_camera_id);
      return false;
    }

    if (is_dynamic_output) {
      auto dynamic_physical_output_formats =
          physical_map.at(stream.physical_camera_id)
              ->GetDynamicPhysicalStreamOutputFormats();
      if (dynamic_physical_output_formats.find(stream.format) ==
          dynamic_physical_output_formats.end()) {
        ALOGE("%s: Unsupported physical stream format %d", __FUNCTION__,
              stream.format);
        return false;
      }
    }

    if (stream.dynamic_profile !=
        ANDROID_REQUEST_AVAILABLE_DYNAMIC_RANGE_PROFILES_MAP_STANDARD) {
      ALOGE("%s: 10-bit dynamic range output not supported on this device!",
            __FUNCTION__);
      return false;
    }

    switch (stream.format) {
      case HAL_PIXEL_FORMAT_BLOB:
        if ((stream.data_space != HAL_DATASPACE_V0_JFIF) &&
            (stream.data_space != HAL_DATASPACE_UNKNOWN)) {
          ALOGE("%s: Unsupported Blob dataspace 0x%x", __FUNCTION__,
                stream.data_space);
          return false;
        }
        if (stream.is_physical_camera_stream) {
          stalling_stream_count[stream.physical_camera_id]++;
        } else {
          for (const auto& p : physical_map) {
            stalling_stream_count[p.first]++;
          }
        }
        break;
      default:
        if (stream.is_physical_camera_stream) {
          processed_stream_count[stream.physical_camera_id]++;
        } else {
          for (const auto& p : physical_map) {
            processed_stream_count[p.first]++;
          }
        }
    }

    auto output_sizes =
        is_dynamic_output
            ? physical_map.at(stream.physical_camera_id)
                  ->GetDynamicPhysicalStreamOutputSizes(stream.format)
            : stream.is_physical_camera_stream
                  ? physical_map.at(stream.physical_camera_id)
                        ->GetOutputSizes(stream.format)
                  : config_map.GetOutputSizes(stream.format);

    auto stream_size = std::make_pair(stream.width, stream.height);
    if (output_sizes.find(stream_size) == output_sizes.end()) {
      ALOGE("%s: Stream with size %dx%d and format 0x%x is not supported!",
            __FUNCTION__, stream.width, stream.height, stream.format);
      return false;
    }


    if (!sensor_chars.at(logical_id).support_stream_use_case) {
      if (stream.use_case != ANDROID_SCALER_AVAILABLE_STREAM_USE_CASES_DEFAULT) {
        ALOGE("%s: Camera device doesn't support non-default stream use case!",
              __FUNCTION__);
        return false;
      }
    } else if (stream.use_case >
               sensor_chars.at(logical_id).end_valid_stream_use_case) {
      ALOGE("%s: Stream with use case %d is not supported!", __FUNCTION__,
            stream.use_case);
      return false;
    }
  }

  for (const auto& stalling_count : stalling_stream_count) {
    if (stalling_count.second >
        sensor_chars.at(stalling_count.first).max_stalling_streams) {
      ALOGE("%s: Stalling streams maximum %u exceeds supported maximum %u",
            __FUNCTION__, stalling_count.second,
            sensor_chars.at(stalling_count.first).max_stalling_streams);
      return false;
    }
  }

  for (const auto& processed_count : processed_stream_count) {
    if (processed_count.second >
        sensor_chars.at(processed_count.first).max_processed_streams) {
      ALOGE("%s: Processed streams maximum %u exceeds supported maximum %u",
            __FUNCTION__, processed_count.second,
            sensor_chars.at(processed_count.first).max_processed_streams);
      return false;
    }
  }

  if (input_stream_count > sensor_chars.at(logical_id).max_input_streams) {
    ALOGE("%s: Input stream maximum %u exceeds supported maximum %u",
          __FUNCTION__, input_stream_count,
          sensor_chars.at(logical_id).max_input_streams);
    return false;
  }

  return true;
}

sp<CameraSensor> CameraSensor::CreateSensor() {
  return new VsockSensor();
}

/** Static members for VsockSensor */
VsockCameraServer VsockSensor::server_ = VsockCameraServer();
const nsecs_t VsockSensor::kMinVerticalBlank = 10000L;
const uint32_t VsockSensor::kMaxRAWStreams = 0;
const uint32_t VsockSensor::kMaxProcessedStreams = 2;
const uint32_t VsockSensor::kMaxStallingStreams = 1;
const uint32_t VsockSensor::kMaxInputStreams = 0;

VsockSensor::VsockSensor() : Thread(false), got_vsync_(false) {
  if (!server_.isRunning()) {
    server_.initialize();
  }
}

VsockSensor::~VsockSensor() {
  ShutDown();
}

status_t VsockSensor::StartUp(
    uint32_t logical_camera_id,
    std::unique_ptr<LogicalCharacteristics> logical_chars) {
  if (isRunning()) {
    return OK;
  }

  if (logical_chars.get() == nullptr) {
    return BAD_VALUE;
  }

  chars_ = std::move(logical_chars);
  auto device_chars = chars_->find(logical_camera_id);
  if (device_chars == chars_->end()) {
    ALOGE(
        "%s: Logical camera id: %u absent from logical camera characteristics!",
        __FUNCTION__, logical_camera_id);
    return BAD_VALUE;
  }

  for (const auto& it : *chars_) {
    if (!AreCharacteristicsSupported(it.second)) {
      ALOGE("%s: Sensor characteristics for camera id: %u not supported!",
            __FUNCTION__, it.first);
      return BAD_VALUE;
    }
  }

  logical_camera_id_ = logical_camera_id;
  jpeg_compressor_ = std::make_unique<JpegCompressor>();

  auto res = run(LOG_TAG, ANDROID_PRIORITY_URGENT_DISPLAY);
  if (res != OK) {
    ALOGE("Unable to start up sensor capture thread: %d", res);
  }

  return res;
}

status_t VsockSensor::ShutDown() {
  int res;
  res = requestExitAndWait();
  if (res != OK) {
    ALOGE("Unable to shut down sensor capture thread: %d", res);
  }
  return res;
}

void VsockSensor::SetCurrentRequest(
    std::unique_ptr<LogicalCameraSettings> logical_settings,
    std::unique_ptr<HwlPipelineResult> result,
    std::unique_ptr<HwlPipelineResult> partial_result,
    __unused std::unique_ptr<Buffers> input_buffers,
    std::unique_ptr<Buffers> output_buffers) {
  Mutex::Autolock lock(control_mutex_);
  current_settings_ = std::move(logical_settings);
  current_result_ = std::move(result);
  current_output_buffers_ = std::move(output_buffers);
  partial_result_ = std::move(partial_result);
}

bool VsockSensor::WaitForVSyncLocked(nsecs_t reltime) {
  got_vsync_ = false;
  while (!got_vsync_) {
    auto res = vsync_.waitRelative(control_mutex_, reltime);
    if (res != OK && res != TIMED_OUT) {
      ALOGE("%s: Error waiting for VSync signal: %d", __FUNCTION__, res);
      return false;
    }
  }

  return got_vsync_;
}

bool VsockSensor::WaitForVSync(nsecs_t reltime) {
  Mutex::Autolock lock(control_mutex_);

  return WaitForVSyncLocked(reltime);
}

status_t VsockSensor::Flush() {
  Mutex::Autolock lock(control_mutex_);
  auto ret = WaitForVSyncLocked(kSupportedFrameDurationRange[1]);

  // First recreate the jpeg compressor. This will abort any ongoing processing
  // and flush any pending jobs.
  jpeg_compressor_ = std::make_unique<JpegCompressor>();

  if ((current_output_buffers_.get() != nullptr) &&
      (!current_output_buffers_->empty())) {
    for (const auto& buffer : *current_output_buffers_) {
      buffer->stream_buffer.status = BufferStatus::kError;
    }

    if ((current_result_.get() != nullptr) &&
        (current_result_->result_metadata.get() != nullptr)) {
      if (current_output_buffers_->at(0)->callback.notify != nullptr) {
        NotifyMessage msg{
            .type = MessageType::kError,
            .message.error = {
                .frame_number = current_output_buffers_->at(0)->frame_number,
                .error_stream_id = -1,
                .error_code = ErrorCode::kErrorResult,
            }};

        current_output_buffers_->at(0)->callback.notify(
            current_result_->pipeline_id, msg);
      }
    }

    current_output_buffers_->clear();
  }

  return ret ? OK : TIMED_OUT;
}

nsecs_t VsockSensor::getSystemTimeWithSource(uint32_t timestamp_source) {
  if (timestamp_source == ANDROID_SENSOR_INFO_TIMESTAMP_SOURCE_REALTIME) {
    return systemTime(SYSTEM_TIME_BOOTTIME);
  }
  return systemTime(SYSTEM_TIME_MONOTONIC);
}

bool VsockSensor::threadLoop() {
  ATRACE_CALL();
  /**
   * Sensor capture operation main loop.
   *
   */

  /**
   * Stage 1: Read in latest control parameters
   */
  std::unique_ptr<Buffers> next_buffers;
  std::unique_ptr<HwlPipelineResult> next_result;
  std::unique_ptr<HwlPipelineResult> partial_result;
  std::unique_ptr<LogicalCameraSettings> settings;
  HwlPipelineCallback callback = {nullptr, nullptr};
  {
    Mutex::Autolock lock(control_mutex_);
    std::swap(settings, current_settings_);
    std::swap(next_buffers, current_output_buffers_);
    std::swap(next_result, current_result_);
    std::swap(partial_result, partial_result_);

    // Signal VSync for start of readout
    ALOGVV("Sensor VSync");
    got_vsync_ = true;
    vsync_.signal();
  }

  auto frame_duration = VsockSensor::kSupportedFrameDurationRange[0];
  auto exposure_time = VsockSensor::kSupportedExposureTimeRange[0];
  uint32_t timestamp_source = ANDROID_SENSOR_INFO_TIMESTAMP_SOURCE_UNKNOWN;
  // Frame duration must always be the same among all physical devices
  if ((settings.get() != nullptr) && (!settings->empty())) {
    frame_duration = settings->begin()->second.frame_duration;
    exposure_time = settings->begin()->second.exposure_time;
    timestamp_source = settings->begin()->second.timestamp_source;
  }

  nsecs_t start_real_time = getSystemTimeWithSource(timestamp_source);
  // Stagefright cares about system time for timestamps, so base simulated
  // time on that.
  nsecs_t frame_end_real_time = start_real_time + frame_duration;

  /**
   * Stage 2: Capture new image
   */
  next_capture_time_ = frame_end_real_time;
  next_readout_time_ = frame_end_real_time + exposure_time;

  if ((next_buffers != nullptr) && (settings != nullptr)) {
    callback = next_buffers->at(0)->callback;
    if (callback.notify != nullptr) {
      NotifyMessage msg{
          .type = MessageType::kShutter,
          .message.shutter = {
              .frame_number = next_buffers->at(0)->frame_number,
              .timestamp_ns = static_cast<uint64_t>(next_capture_time_),
              .readout_timestamp_ns =
                  static_cast<uint64_t>(next_readout_time_)}};
      callback.notify(next_result->pipeline_id, msg);
    }
    auto b = next_buffers->begin();
    while (b != next_buffers->end()) {
      auto device_settings = settings->find((*b)->camera_id);
      if (device_settings == settings->end()) {
        ALOGE("%s: Sensor settings absent for device: %d", __func__,
              (*b)->camera_id);
        b = next_buffers->erase(b);
        continue;
      }

      auto device_chars = chars_->find((*b)->camera_id);
      if (device_chars == chars_->end()) {
        ALOGE("%s: Sensor characteristics absent for device: %d", __func__,
              (*b)->camera_id);
        b = next_buffers->erase(b);
        continue;
      }

      (*b)->stream_buffer.status = BufferStatus::kOk;

      auto yuv_input = GetVsockYUV420Frame();
      switch ((*b)->format) {
        case PixelFormat::BLOB:
          if ((*b)->dataSpace == HAL_DATASPACE_V0_JFIF) {
            auto jpeg_input = std::make_unique<JpegYUV420Input>();
            jpeg_input->width = (*b)->width;
            jpeg_input->height = (*b)->height;
            jpeg_input->color_space = (*b)->color_space;
            auto img =
                new uint8_t[(jpeg_input->width * jpeg_input->height * 3) / 2];
            jpeg_input->yuv_planes = {
                .img_y = img,
                .img_cb = img + jpeg_input->width * jpeg_input->height,
                .img_cr = img + (jpeg_input->width * jpeg_input->height * 5) / 4,
                .y_stride = jpeg_input->width,
                .cbcr_stride = jpeg_input->width / 2,
                .cbcr_step = 1};
            jpeg_input->buffer_owner = true;
            YUV420Frame yuv_output{.width = jpeg_input->width,
                                   .height = jpeg_input->height,
                                   .planes = jpeg_input->yuv_planes};
            auto ret = ProcessYUV420(yuv_input, yuv_output);
            if (ret != 0) {
              (*b)->stream_buffer.status = BufferStatus::kError;
              break;
            }

            auto jpeg_job = std::make_unique<JpegYUV420Job>();
            jpeg_job->exif_utils = std::unique_ptr<ExifUtils>(
                ExifUtils::Create(device_chars->second));
            jpeg_job->input = std::move(jpeg_input);
            // If jpeg compression is successful, then the jpeg compressor
            // must set the corresponding status.
            (*b)->stream_buffer.status = BufferStatus::kError;
            std::swap(jpeg_job->output, *b);
            jpeg_job->result_metadata =
                HalCameraMetadata::Clone(next_result->result_metadata.get());

            Mutex::Autolock lock(control_mutex_);
            jpeg_compressor_->QueueYUV420(std::move(jpeg_job));
          } else {
            ALOGE("%s: Format %x with dataspace %x is TODO", __FUNCTION__,
                  (*b)->format, (*b)->dataSpace);
            (*b)->stream_buffer.status = BufferStatus::kError;
          }
          break;
        case PixelFormat::YCRCB_420_SP:
        case PixelFormat::YCBCR_420_888: {
          YUV420Frame yuv_output{.width = (*b)->width,
                                 .height = (*b)->height,
                                 .planes = (*b)->plane.img_y_crcb};
          auto ret =
              ProcessYUV420(yuv_input, yuv_output);
          if (ret != 0) {
            (*b)->stream_buffer.status = BufferStatus::kError;
          }
        } break;
        default:
          ALOGE("%s: Unknown format %x, no output", __FUNCTION__, (*b)->format);
          (*b)->stream_buffer.status = BufferStatus::kError;
          break;
      }

      b = next_buffers->erase(b);
    }
  }

  nsecs_t work_done_real_time = getSystemTimeWithSource(timestamp_source);
  // Returning the results at this point is not entirely correct from timing
  // perspective. Under ideal conditions where 'ReturnResults' completes
  // in less than 'time_accuracy' we need to return the results after the
  // frame cycle expires. However under real conditions various system
  // components like SurfaceFlinger, Encoder, LMK etc. could be consuming most
  // of the resources and the duration of "ReturnResults" can get comparable to
  // 'kDefaultFrameDuration'. This will skew the frame cycle and can result in
  // potential frame drops. To avoid this scenario when we are running under
  // tight deadlines (less than 'kReturnResultThreshod') try to return the
  // results immediately. In all other cases with more relaxed deadlines
  // the occasional bump during 'ReturnResults' should not have any
  // noticeable effect.
  if ((work_done_real_time + kReturnResultThreshod) > frame_end_real_time) {
    ReturnResults(callback, std::move(settings), std::move(next_result), std::move(partial_result));
  }

  work_done_real_time = getSystemTimeWithSource(timestamp_source);
  ALOGVV("Sensor vertical blanking interval");
  const nsecs_t time_accuracy = 2e6;  // 2 ms of imprecision is ok
  if (work_done_real_time < frame_end_real_time - time_accuracy) {
    timespec t;
    t.tv_sec = (frame_end_real_time - work_done_real_time) / 1000000000L;
    t.tv_nsec = (frame_end_real_time - work_done_real_time) % 1000000000L;

    int ret;
    do {
      ret = nanosleep(&t, &t);
    } while (ret != 0);
  }

  ReturnResults(callback, std::move(settings), std::move(next_result), std::move(partial_result));

  return true;
};

void VsockSensor::ReturnResults(
    HwlPipelineCallback callback,
    std::unique_ptr<LogicalCameraSettings> settings,
    std::unique_ptr<HwlPipelineResult> result,
    std::unique_ptr<HwlPipelineResult> partial_result) {
  if ((callback.process_pipeline_result != nullptr) &&
      (result.get() != nullptr) && (result->result_metadata.get() != nullptr)) {
    auto logical_settings = settings->find(logical_camera_id_);
    if (logical_settings == settings->end()) {
      ALOGE("%s: Logical camera id: %u not found in settings!", __FUNCTION__,
            logical_camera_id_);
      return;
    }
    auto device_chars = chars_->find(logical_camera_id_);
    if (device_chars == chars_->end()) {
      ALOGE("%s: Sensor characteristics absent for device: %d", __func__,
            logical_camera_id_);
      return;
    }
    result->result_metadata->Set(ANDROID_SENSOR_TIMESTAMP, &next_capture_time_,
                                 1);

    // Partial result count for partial result is set to a value
    // only when partial results are supported
    if (partial_result->partial_result != 0) {
      callback.process_pipeline_result(std::move(partial_result));
    }
    callback.process_pipeline_result(std::move(result));
  }
}

VsockSensor::YUV420Frame VsockSensor::GetVsockYUV420Frame() {
  VsockCameraServerSettings settings;
  current_frame_ = server_.getFrame(settings);

  auto frame_size = settings.width * settings.height;
  auto chroma_width = settings.width / 2;
  auto chroma_height = settings.height / 2;
  auto chroma_size = chroma_width * chroma_height;

  auto frame_data = (uint8_t *) &(*current_frame_)[0];

  auto frame = YUV420Frame {
    .width = settings.width,
    .height = settings.height,
    .planes = YCbCrPlanes {
      .img_y = frame_data,
      .img_cb = frame_data + frame_size,
      .img_cr = frame_data + frame_size + chroma_size,
      .y_stride = settings.width,
      .cbcr_stride = chroma_width,
      .cbcr_step = 1,
      .bytesPerPixel = 1
    }
  };

  return frame;
}

status_t VsockSensor::ProcessYUV420(const YUV420Frame& input, const YUV420Frame& output) {
  ATRACE_CALL();
  size_t input_width, input_height;
  YCbCrPlanes input_planes, output_planes;
  std::vector<uint8_t> temp_yuv, temp_output_uv, temp_input_uv;
  input_width = input.width;
  input_height = input.height;
  input_planes = input.planes;

  output_planes = output.planes;
  auto ret = I420Scale(
      input_planes.img_y, input_planes.y_stride, input_planes.img_cb,
      input_planes.cbcr_stride, input_planes.img_cr, input_planes.cbcr_stride,
      input_width, input_height, output_planes.img_y, output_planes.y_stride,
      output_planes.img_cb, output_planes.cbcr_stride, output_planes.img_cr,
      output_planes.cbcr_stride, output.width, output.height,
      libyuv::kFilterNone);
  if (ret != 0) {
    ALOGE("%s: Failed during YUV scaling: %d", __FUNCTION__, ret);
    return ret;
  }

  return ret;
}

}  // namespace android
