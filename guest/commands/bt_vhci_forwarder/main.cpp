/*
 * Copyright (C) 2021 The Android Open Source Project
 *
 * Licensed under the Apache License, Version 2.0 (the "License");
 * you may not use this file except in compliance with the License.
 * You may obtain a copy of the License at
 *
 *      http://www.apache.org/licenses/LICENSE-2.0
 * Unless required by applicable law or agreed to in writing, software
 * distributed under the License is distributed on an "AS IS" BASIS,
 * WITHOUT WARRANTIES OR CONDITIONS OF ANY KIND, either express or implied.
 * See the License for the specific language governing permissions and
 * limitations under the License.
 */

#include <fcntl.h>
#include <sys/ioctl.h>
#include <sys/param.h>
#include <sys/poll.h>
#include <sys/uio.h>
#include <termios.h>
#include <unistd.h>

#include <gflags/gflags.h>

#include "android-base/logging.h"

DEFINE_string(virtio_console_dev, "", "virtio-console device path");

static int setTerminalRaw(int fd_) {
  termios terminal_settings;
  int rval = tcgetattr(fd_, &terminal_settings);
  if (rval < 0) {
    return rval;
  }

  cfmakeraw(&terminal_settings);
  return tcsetattr(fd_, TCSANOW, &terminal_settings);
}

int main(int argc, char** argv) {
  gflags::ParseCommandLineFlags(&argc, &argv, true);

  int virtio_fd = open(FLAGS_virtio_console_dev.c_str(), O_RDWR | O_NOCTTY);
  if (virtio_fd < 0) {
    PLOG(ERROR) << "Unable to open " << FLAGS_virtio_console_dev;
    return -1;
  }

  setTerminalRaw(virtio_fd);

  // This procedure is implemented in hciattach for the blueZ stack.
  // The constants are copied from the kernel bluetooth header.

  constexpr int HCIUARTSETFLAGS = _IOW('U', 203, int);
  constexpr int HCIUARTSETPROTO = _IOW('U', 200, int);
  constexpr int HCI_UART_H4 = 0;

  // Set TTY to N_HCI line discipline.
  int i = N_HCI;
  if (ioctl(virtio_fd, TIOCSETD, &i) < 0) {
    PLOG(ERROR) << "Unable to set line discipline";
    return -1;
  }

  // No flow control, no power management.
  if (ioctl(virtio_fd, HCIUARTSETFLAGS, 0) < 0) {
    PLOG(ERROR) << "Unable to set UART flags";
    return -1;
  }

  if (ioctl(virtio_fd, HCIUARTSETPROTO, HCI_UART_H4) < 0) {
    LOG(ERROR) << "Unable to set UART proto";
    return -1;
  }

  LOG(INFO) << "Successfully configured virtio-console device << "
            << FLAGS_virtio_console_dev;

  // Need to stay alive to keep the device up.
  for (;;) {
    sleep(10);
  }
  return 0;
}
