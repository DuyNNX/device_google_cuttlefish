/*
 * Copyright 2023 The Android Open Source Project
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

/**
 * Userspace APIs for /dev/virtual_nci.
 *
 * Caller has responsibility to manage synchronization.
 */

#include "Cf_virtual_nci.h"

#include <errno.h>
#include <fcntl.h>
#include <netlink/errno.h>
#include <unistd.h>

static struct virtual_nci_state_struct {
  int dev_fd = -1;
} virtual_nci_state_data;

nl_err_t Cf_virtual_nci_open() {
  // virtual_nci registers itself to the NFC subsystem when it's opened.
  // Open the /dev/virtual_nci to m
  virtual_nci_state_data.dev_fd = open("/dev/virtual_nci", O_RDWR);
  if (virtual_nci_state_data.dev_fd < 0) {
    return nl_syserr2nlerr(errno);
  }

  return NLE_SUCCESS;
}

nl_err_t Cf_virtual_nci_close() {
  if (virtual_nci_state_data.dev_fd >= 0) {
    close(virtual_nci_state_data.dev_fd);
    virtual_nci_state_data.dev_fd = -1;
  }

  return NLE_SUCCESS;
}

