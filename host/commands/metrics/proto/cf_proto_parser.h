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
		kCuttlefishEventTypeStart = MetricsEvent_EventType_CUTTLEFISH_EVENT_TYPE_START,
		kCuttlefishEventTypeStop = MetricsEvent_EventType_CUTTLEFISH_EVENT_TYPE_STOP,
	};

	enum ErrorType {
		kCuttlefishErrorTypeUnspecified = MetricsEvent_ErrorType_CUTTLEFISH_ERROR_TYPE_UNSPECIFIED,
	};

	struct MetricsEvent {
		EventType event_type;
		ErrorType error_type;
		Timestamp* timestamp_ms;
		Duration* elapsed_time_ms;
	};
	
	struct CuttlefishLogEvent {
		Timestamp* timestamp_ms;
		DeviceType device_type;
		std::string device_id;
		std::string cuttlefish_version;
		MetricsEvent* metrics_event;
	};

	static CuttlefishLogEvent* generateEvent(void);
	MetricsEvent* generateMetricsEvent(const MetricsEvent& event);
};
