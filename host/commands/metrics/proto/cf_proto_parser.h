// Copyright (C) 2020 The Android Open Source Project
//
// Licensed under the Apache License, Version 2.0 (the "License");
// you may not use this file except in compliance with the License.
// You may obtain a copy of the License at
//
//      http://www.apache.org/licenses/LICENSE-2.0
//
// Unless required by applicable law or agreed to in writing, software
// distributed under the License is distributed on an "AS IS" BASIS,
// WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
// See the License for the specific language governing permissions and
// limitations under the License.

// pragma is used here to disable the warnings emitted from the protobuf
// headers. By adding #pragma before including cf_log.pb.h, it suppresses
// protobuf warnings, but allows the rest of the files to continuing using
// the current flags.

// This file should be included instead of directly including cf_log.pb.h

#pragma once
#include "host/commands/metrics/proto/cf_proto_header.h"

class CuttlefishProtoMessage {
public:
	CuttlefishProtoMessage();
	~CuttlefishProtoMessage();

	struct Duration {
		int64_t seconds;
		int32_t nanos;
	};

	struct Timestamp {
		int64_t seconds;
		int32_t nanos;
	};

	enum DeviceType {
		kCuttlefishDeviceTypeUnspecified = CuttlefishLogEvent_DeviceType_CUTTLEFISH_DEVICE_TYPE_UNSPECIFIED,
		kCuttlefishDeviceTypeHost = CuttlefishLogEvent_DeviceType_CUTTLEFISH_DEVICE_TYPE_HOST,
		kCuttlefishDeviceTypeGuest = CuttlefishLogEvent_DeviceType_CUTTLEFISH_DEVICE_TYPE_GUEST,
	};

	enum EventType {
		kCuttlefishEventTypeUnspecified = MetricsEvent_EventType_CUTTLEFISH_EVENT_TYPE_UNSPECIFIED,
		kCuttlefishEventTypeError = MetricsEvent_EventType_CUTTLEFISH_EVENT_TYPE_ERROR,
		kCuttlefishEventTypeInstantiation = MetricsEvent_EventType_CUTTLEFISH_EVENT_TYPE_VM_INSTANTIATION,
		kCuttlefishEventTypeBoot = MetricsEvent_EventType_CUTTLEFISH_EVENT_TYPE_DEVICE_BOOT,
		kCuttlefishEventTypeLockScreen = MetricsEvent_EventType_CUTTLEFISH_EVENT_TYPE_LOCK_SCREEN_AVAILABLE,
		kCuttlefishEventTypeStop = MetricsEvent_EventType_CUTTLEFISH_EVENT_TYPE_VM_STOP,
	};

	enum OsType {
	  kCuttlefishOsTypeUnspecified = MetricsEvent_OsType_CUTTLEFISH_OS_TYPE_UNSPECIFIED,
	  kCuttlefishOsTypeLinuxX86 = MetricsEvent_OsType_CUTTLEFISH_OS_TYPE_LINUX_X86,
	  kCuttlefishOsTypeLinuxX86_64 = MetricsEvent_OsType_CUTTLEFISH_OS_TYPE_LINUX_X86_64,
	  kCuttlefishOsTypeAarch32 = MetricsEvent_OsType_CUTTLEFISH_OS_TYPE_LINUX_AARCH32,
	  kCuttlefishOsTypeAarch64 = MetricsEvent_OsType_CUTTLEFISH_OS_TYPE_LINUX_AARCH64,
	};

	enum VmmType {
		kCuttlefishVmmTypeUnspecified = MetricsEvent_VmmType_CUTTLEFISH_VMM_TYPE_UNSPECIFIED,
		kCuttlefishVmmTypeCrosVm = MetricsEvent_VmmType_CUTTLEFISH_VMM_TYPE_CROSVM,
		kCuttlefishVmmTypeQemu = MetricsEvent_VmmType_CUTTLEFISH_VMM_TYPE_QEMU,
	};

	enum ErrorType {
		kCuttlefishErrorTypeUnspecified = MetricsEvent_ErrorType_CUTTLEFISH_ERROR_TYPE_UNSPECIFIED,
	};

	struct MetricsEvent {
		EventType event_type;
		ErrorType error_type;
		Timestamp* timestamp_ms;
		Duration* elapsed_time_ms;
		OsType os_type;
		std::string os_version;
		int api_level;
		VmmType vmm_type;
		std::string vmm_version;
		std::string company;
		std::vector<std::string> launch_cvd_flags;
		bool exists_system_image_spec;
		bool exists_boot_image_spec;
		bool exists_bootloader_spec;
		bool exists_composite_disk_spec;
		bool exists_data_image_spec;
		bool exists_metadata_image_spec;
		bool exists_misc_image_spec;
		bool exists_qemu_binary_spec;
		bool exists_super_image_spec;
		bool exists_vendor_boot_image_spec;
	};

	struct CuttlefishLogEvent {
		Timestamp* timestamp_ms;
		DeviceType device_type;
		std::string device_id;
		std::string session_id;
		std::string cuttlefish_version;
		MetricsEvent* metrics_event;
	};

	static CuttlefishLogEvent* generateEvent(void);
	MetricsEvent* generateMetricsEvent(const MetricsEvent& event);
};
