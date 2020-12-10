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

#include <sys/ipc.h>
#include <sys/msg.h>
#include <fstream>
#include "msg_queue.h"

namespace cuttlefish {

int msg_queue_create(string path, char proj_id)
{
  // key file must exist before calling ftok
  fstream fs;
  fs.open(path, ios::out);
  fs.close();

	// only the owning user has access
	key_t key = ftok(path.c_str(), proj_id);
	if (key < 0) {
		return key;
	}
	int queue_id = msgget(key, 0);
	if (queue_id < 0) {
		queue_id = msgget(key, IPC_CREAT | IPC_EXCL | 0600);
	}
	return queue_id;
}

void msg_queue_destroy(int msgid)
{
	msgctl(msgid, IPC_RMID, NULL);
}

int msg_queue_send(int msgid, void* data, size_t size, bool block)
{
	// returns EAGAIN if queue is full and non-blocking
	int msgflg = block ? 0 : IPC_NOWAIT;
	return msgsnd(msgid, data, size, msgflg);
}

// If msgtyp is 0, then the first message in the queue is read.
// If msgtyp is greater than 0, then the first message in the queue of type
// msgtyp is read.
// If msgtyp is less than 0, then the first message in the queue with the lowest
// type less than or equal to the absolute value of msgtyp will be read.
ssize_t msg_queue_receive(int msgid, void* data, size_t size, long msgtyp, bool block)
{
	// System call fails with errno set to ENOMSG if queue is empty and non-blocking.
	int msgflg = block ? 0 : IPC_NOWAIT;
	return msgrcv(msgid, data, size, msgtyp, msgflg);
}

}
