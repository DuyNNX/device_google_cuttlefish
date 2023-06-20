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

#ifndef _VENDOR_NL_NFC_H_
#define _VENDOR_NL_NFC_H_

#include <cstdint>

typedef int nl_err_t;

// There would be 1 NFC device for Cuttlefish, but just in case.
#define NFC_DEVICES_MAX 3

struct nfc_device_struct {
  uint32_t dev_idx;
  const char* name;
  uint32_t protocols;
};

struct nfc_devices_struct {
  int num;
  struct nfc_device_struct nfc_device_data[NFC_DEVICES_MAX];
};

nl_err_t nl_nfc_connect(struct nl_sock** nl_socket, int* nl_family);
nl_err_t nl_nfc_get_devices(struct nl_sock* nl_socket, int nl_family,
                            struct nfc_devices_struct* nfc_devices_data);
nl_err_t nl_nfc_send_command(struct nl_sock* nl_socket, int nl_family,
                             uint32_t dev_idx, int cmd);

#endif /* _VENDOR_HAL_NL_NFC_H_ */

