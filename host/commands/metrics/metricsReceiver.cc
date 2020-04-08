//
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

#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <time.h>
#include <sys/ipc.h> 
#include <sys/msg.h> 
#include <curl/curl.h>
#include <android-base/logging.h>
#include "host/commands/metrics/metrics.h"
#include "host/libs/msg_queue/msg_queue.h"
#include "host/commands/metrics/proto/cf_proto_header.h"
#include "host/commands/metrics/proto/cf_proto_parser.h"

// TODO: https://play.googleapis.com/log
const char* logEndpoint = "http://localhost:27910/log";

namespace cvd {

void metricsLogStart(time_t foo)
{
    bool gzipped = false;

    LogRequest log_request;
    CuttlefishProtoMessage::CuttlefishLogEvent* event = CuttlefishProtoMessage::generateEvent();
    event->timestamp_ms->seconds = foo;
    event->metrics_event->timestamp_ms->seconds = foo;
    event->metrics_event->event_type = CuttlefishProtoMessage::kCuttlefishEventTypeStart;
    log_request->set_request_time_ms(foo * 1000);
    log_request.SerializeAsString();

    curl_global_init(CURL_GLOBAL_ALL);
    CURL* curl = curl_easy_init();
    if (curl) {
        curl_easy_setopt(curl, CURLOPT_URL, logEndpoint);
        curl_easy_setopt(curl, CURLOPT_POSTFIELDS, "foo=bar");

        struct curl_slist *chunk = NULL;
        // If identifying logs by device
        chunk = curl_slist_append(chunk, "Cookie: NID=<zwieback NID>");
        // If authenticating the logs for a Gaia user
        chunk = curl_slist_append(chunk, "Authorization: Bearer <oauth2 token>");
        if (gzipped) {
            chunk = curl_slist_append(chunk, "Gzip: Content-Encoding: gzip");
            chunk = curl_slist_append(chunk, "Content-Type: application/x-gzip");
        }
        curl_easy_setopt(curl, CURLOPT_HTTPHEADER, chunk);

        CURLcode res = curl_easy_perform(curl);
        if (res != CURLE_OK) {
            LOG(ERROR) << "curl_easy_perform() failed: " << curl_easy_strerror(res);
        }
        curl_easy_cleanup(curl);
    }
    curl_global_cleanup();
}

void metricsReceiveStart(msg_buffer* message)
{
    time_t now;
    memcpy(&now, message->msg_data, sizeof(now));
    metricsLogStart(now);
}

void metricsReceiver()
{
    static int msgid = msg_queue_create();

    while (true) {
        msg_buffer message;
        msg_queue_receive(msgid, &message, sizeof(message));

        switch (message.msg_type) {
            case 1:
                metricsReceiveStart(&message);
                break;
            default:
                // unhandled
                break;
        }
    }
} 

}
