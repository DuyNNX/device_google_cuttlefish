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

#include <android-base/logging.h>
#include <android-base/properties.h>
#include <android-base/stringprintf.h>

#include "Cf_virtual_nci.h"

#include <errno.h>
#include <fcntl.h>
#include <linux/nfc.h>
#include <netlink/errno.h>
#include <netlink/socket.h>
#include <poll.h>
#include <string.h>
#include <unistd.h>

using android::base::StringPrintf; //jaewan
static struct virtual_nci_state_struct {
  int dev_fd = -1;
  struct nl_sock* nl_sock = NULL;
  int nl_family = 0;
  int dev_idx = -1;
} virtual_nci_state_data;


nl_err_t Cf_virtual_nci_open() {
  // Step 1: Register virtual_nci to NFC subsystem.
  // virtual_nci registers itself to the NFC subsystem when it's opened.
  // Open the /dev/virtual_nci to m
  virtual_nci_state_data.dev_fd = open("/dev/virtual_nci", O_RDWR);
  if (virtual_nci_state_data.dev_fd < 0) {
LOG(ERROR) << StringPrintf("jaewan %s Failed to get fd", __func__);
    return nl_syserr2nlerr(errno);
  }
LOG(ERROR) << StringPrintf("jaewan %s ok fd=%d", __func__, virtual_nci_state_data.dev_fd);

  // Step 2: Device up -- read/write() will handle NCI state manipulations.
  // Step 2.1: Conncet to NFC subsystem
  nl_err_t ret;
  struct nfc_devices_struct devices;
  ret = nl_nfc_connect(&virtual_nci_state_data.nl_sock,
                       &virtual_nci_state_data.nl_family);
  if (ret) {
LOG(ERROR) << StringPrintf("jaewan %s Failed to connect netlink, ret=%d", __func__, ret);
    goto error;
  }

  memset(&devices, 0, sizeof(devices));
  ret = nl_nfc_get_devices(virtual_nci_state_data.nl_sock,
                           virtual_nci_state_data.nl_family,
                           &devices);
  if (ret) {
LOG(ERROR) << StringPrintf("jaewan %s Failed to get devicesnetlink, ret=%d", __func__, ret);
    goto error;
  }

  if (devices.num != 1) {
    // There should be only one device.
LOG(ERROR) << StringPrintf("jaewan %s Failed to decide single device, ret=%d, num=%d", __func__, ret, devices.num);
    ret = -NLE_FAILURE;
    goto error;
  }

  ret = nl_nfc_send_command(virtual_nci_state_data.nl_sock,
                            virtual_nci_state_data.nl_family,
                            devices.nfc_device_data[0].dev_idx,
                            NFC_CMD_DEV_UP);
  if (ret) {
LOG(ERROR) << StringPrintf("jaewan %s Failed to send cmd, ret=%d", __func__, ret);
    goto error;
  }
  return NLE_SUCCESS;

error:
  Cf_virtual_nci_close();

  return ret;
}

nl_err_t Cf_virtual_nci_write(uint16_t data_len, const uint8_t* p_data) {
  int ret = write(virtual_nci_state_data.dev_fd, p_data, data_len);
  if (ret < 0) {
    return nl_syserr2nlerr(errno);
  }

  return NLE_SUCCESS;
}

nl_err_t Cf_virtual_nci_poll_for_data(int control_fd, uint16_t* buf_len, uint8_t* p_buf) {
  int ret;
  struct pollfd fds[2];
  memset(fds, 0, sizeof(fds));

  fds[0].fd = virtual_nci_state_data.dev_fd;
  fds[0].events = POLLIN | POLLERR;
  fds[1].fd = control_fd;
  fds[1].events = POLLIN | POLLERR;

    LOG(ERROR) << StringPrintf("jaewan %s started, fd[0]=%d, fd[1]=%d", __func__, fds[0].fd, fds[1].fd);
    { // do not submit this block
        ret = read(virtual_nci_state_data.dev_fd, p_buf, *buf_len);
        if (ret < 0) {
          return nl_syserr2nlerr(errno);
        }
        *buf_len = ret;
        return 0;
  }
  while (true) {
    ret = poll(fds, 2, -1);
    LOG(ERROR) << StringPrintf("jaewan %s polled once, ret=%d", __func__, ret);
    if (ret == 0) {
      // Impossible, but just in case.
      continue;
    } else if (ret < 0) {
      if (errno == EINTR) {
        continue;
      }
      return nl_syserr2nlerr(errno);
    }

    for (int i = 0; i < 2; i++) {
      if (!(fds[i].revents & POLLIN)) {
        continue;
      }
      if (i == 0) {
    LOG(ERROR) << StringPrintf("jaewan %s polled once, something to read", __func__);
        // Something to read
        ret = read(virtual_nci_state_data.dev_fd, p_buf, *buf_len);
        if (ret < 0) {
          return nl_syserr2nlerr(errno);
        }
        *buf_len = ret;
        return NLE_SUCCESS;
      } else {
    LOG(ERROR) << StringPrintf("jaewan %s polled once, requested to be stopped", __func__);
        // control_fd is signaled for quit
        *buf_len = 0;
        return NLE_SUCCESS;
      }
    }
  }
}

nl_err_t Cf_virtual_nci_close() {
LOG(ERROR) << StringPrintf("jaewan %s", __func__);
  if (virtual_nci_state_data.nl_sock != NULL) {
    nl_socket_free(virtual_nci_state_data.nl_sock);
    virtual_nci_state_data.nl_sock = NULL;
  }

  if (virtual_nci_state_data.dev_fd >= 0) {
    close(virtual_nci_state_data.dev_fd);
    virtual_nci_state_data.dev_fd = -1;
  }

  return NLE_SUCCESS;
}

