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
#include <sys/ipc.h>
#include <sys/msg.h>
#include <string.h>

namespace cvd {

int msg_queue_create(void)
{
    key_t key = ftok("cuttlefish_ipc", 'a');
    int msgid = msgget(key, 0666 | IPC_CREAT); 
    return msgid;
}

void msg_queue_destroy(int msgid)
{
    msgctl(msgid, IPC_RMID, NULL);
}

void msg_queue_send(int msgid, void* data, size_t size)
{
    msgsnd(msgid, data, size, 0); 
}

void msg_queue_receive(int msgid, void* data, size_t size)
{
    msgrcv(msgid, data, size, 1, 0);
} 

void example_send()
{
    struct msg_buffer {
        long mesg_type;
        char mesg_text[100];
    } message;

    int msgid = msg_queue_create();
    message.mesg_type = 1;
    strcpy(message.mesg_text, "test");
    msg_queue_send(msgid, &message, sizeof(message));
    printf("Data sent is: %s\n", message.mesg_text); 
    msg_queue_destroy(msgid);
}

}
