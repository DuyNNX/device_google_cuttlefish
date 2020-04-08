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

#include <string.h>
#include <stdio.h> 
#include <ctime>
#include <sys/ipc.h> 
#include <sys/msg.h> 
#include "host/commands/metrics/metrics.h"
#include "host/libs/msg_queue/msg_queue.h"

namespace cvd {
int metricsSendStart()
{
    std::time_t now = std::time(nullptr);

    static int msgid = msg_queue_create();
    msg_buffer message;
    message.msg_type = 1;
    memcpy(message.msg_data, &now, sizeof(message.msg_data));
    msg_queue_send(msgid, &message, sizeof(message));
    return 0;
} 
}
