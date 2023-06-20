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
 * NL helpers for Cuttlefish's NFC implementation.
 */

#include "Cf_nl_nfc.h"

#include <android-base/logging.h>
#include <android-base/properties.h>
#include <android-base/stringprintf.h>

#include <linux/nfc.h>
#include <netlink/netlink.h>
#include <netlink/genl/genl.h>
#include <netlink/genl/ctrl.h>
#include <netlink/genl/family.h>

using android::base::StringPrintf; //jaewan
static const struct nla_policy nfc_genl_policy[NFC_ATTR_MAX + 1] = {
  [NFC_ATTR_DEVICE_INDEX] = { .type = NLA_U32 },
  [NFC_ATTR_DEVICE_NAME] = { .type = NLA_STRING, .maxlen = NFC_DEVICE_NAME_MAXSIZE },
  [NFC_ATTR_PROTOCOLS] = { .type = NLA_U32 },
  [NFC_ATTR_TARGET_INDEX] = { .type = NLA_U32 },
};

nl_err_t nl_nfc_connect(struct nl_sock** nl_socket, int* nl_family) {
  struct nl_sock* socket = nl_socket_alloc();
  nl_err_t ret;
  int family;
  int group_id;
  if (!socket) {
LOG(ERROR) << StringPrintf("jaewan %s Failed to alloc socket", __func__);
    ret = -NLE_NOMEM;
    goto error;
  }

  ret = genl_connect(socket);
  if (ret) {
LOG(ERROR) << StringPrintf("jaewan %s Failed to con socket, ret=%d", __func__, ret);
    goto error;
  }

  family = genl_ctrl_resolve(socket, NFC_GENL_NAME);
  if (family < 0) {
    ret = family;
LOG(ERROR) << StringPrintf("jaewan %s Failed to resolve fam, ret=%d", __func__, ret);
    goto error;
  }

  group_id = genl_ctrl_resolve_grp(socket, NFC_GENL_NAME,
                                   NFC_GENL_MCAST_EVENT_NAME);
  if (group_id < 0) {
    ret = group_id;
LOG(ERROR) << StringPrintf("jaewan %s Failed to resolve group, ret=%d", __func__, ret);
    goto error;
  }

  ret = nl_socket_add_membership(socket, group_id);
  if (ret) {
LOG(ERROR) << StringPrintf("jaewan %s Failed to add memb, ret=%d", __func__, ret);
    goto error;
  }

  *nl_socket = socket;
  *nl_family = family;

  return NLE_SUCCESS;

error:
  if (socket) {
    nl_socket_free(socket);
  }

  return ret;
}

static int error_handler(struct sockaddr_nl*, struct nlmsgerr* msg,
                         void *arg) {
  nl_err_t* err = (nl_err_t*) arg;
  *err = msg->error;
LOG(ERROR) << StringPrintf("jaewan %s", __func__);
  return NL_STOP;
}

static int ack_handler(struct nl_msg*, void *arg) {
  nl_err_t* done = (nl_err_t*) arg;
  *done = NLE_SUCCESS;
LOG(ERROR) << StringPrintf("jaewan %s", __func__);
  return NL_STOP;
}

static int finish_handler(struct nl_msg*, void *arg) {
  nl_err_t* done = (nl_err_t*) arg;
  *done = NLE_SUCCESS;
LOG(ERROR) << StringPrintf("jaewan %s", __func__);
  return NL_SKIP;
}

static nl_err_t send_and_recv_msgs(struct nl_sock* nl_socket,
                                   struct nl_msg* msg,
                                   int (*handler)(struct nl_msg*, void*),
                                   void* arg) {
  nl_err_t ret;
  nl_err_t err = NLE_SUCCESS;
  nl_err_t done = NLE_BUSY;
  int bytes;
  struct nl_cb* cb = nl_cb_alloc(NL_CB_DEFAULT);
LOG(ERROR) << StringPrintf("jaewan %s recv err", __func__);
  if (!cb) {
LOG(ERROR) << StringPrintf("jaewan %s alloc cb fail", __func__);
    ret = -NLE_NOMEM;
    goto out;
  }

  bytes = nl_send_auto(nl_socket, msg);
  if (bytes < 0) {
    ret = bytes;
LOG(ERROR) << StringPrintf("jaewan %s send auto fail, ret=%d", __func__, ret);
    goto out;
  }

  nl_cb_err(cb, NL_CB_CUSTOM, error_handler, &err);
  nl_cb_set(cb, NL_CB_FINISH, NL_CB_CUSTOM, finish_handler, &done);
  nl_cb_set(cb, NL_CB_ACK, NL_CB_CUSTOM, ack_handler, &done);

  if (handler) {
LOG(ERROR) << StringPrintf("jaewan %s registering handler", __func__);
    nl_cb_set(cb, NL_CB_VALID, NL_CB_CUSTOM, handler, arg);
  }

  // lop until err or done is changed.
LOG(ERROR) << StringPrintf("jaewan %s preloop", __func__);
  while (!err && done == NLE_BUSY) {
LOG(ERROR) << StringPrintf("jaewan %s loop once", __func__);
    ret = nl_recvmsgs(nl_socket, cb);
    if (ret) {
LOG(ERROR) << StringPrintf("jaewan %s recv err, ret=%d", __func__, ret);
      goto out;
    }
  }

  ret = err;

out:
  if (cb) {
    nl_cb_put(cb);
  }
  return ret;
}

static int get_devices_handler(struct nl_msg* msg, void* arg) {
  struct nlmsghdr* nlh = nlmsg_hdr(msg);
  struct nlattr* tb[NFC_ATTR_MAX + 1];
  nl_err_t ret;

  ret = genlmsg_parse(nlh, 0, tb, NFC_ATTR_MAX, nfc_genl_policy);
  if (ret) {
LOG(ERROR) << StringPrintf("jaewan %s malformed nlh", __func__);
    return NL_STOP;
  }

  if (!tb[NFC_ATTR_DEVICE_INDEX] || !tb[NFC_ATTR_DEVICE_NAME]) {
LOG(ERROR) << StringPrintf("jaewan %s missing default", __func__);
    return NL_STOP;
  }

  struct nfc_devices_struct* devices = (struct nfc_devices_struct*) arg;
  int index = devices->num;
  if (index >= NFC_DEVICES_MAX) {
    // To many devices..
LOG(ERROR) << StringPrintf("jaewan %s too many devices", __func__);
    return NL_STOP;
  }

  // This may not be the same as the index appeared in the devices list.
  devices->nfc_device_data[index].dev_idx = nla_get_u32(tb[NFC_ATTR_DEVICE_INDEX]);
  devices->nfc_device_data[index].name = nla_get_string(tb[NFC_ATTR_DEVICE_NAME]);
  devices->nfc_device_data[index].protocols = nla_get_u32(tb[NFC_ATTR_PROTOCOLS]);
  devices->num++;
LOG(ERROR) << StringPrintf("jaewan %s new device idx=%d name=%s", __func__,  devices->nfc_device_data[index].dev_idx,  devices->nfc_device_data[index].name);

  return NL_SKIP;
}

nl_err_t nl_nfc_get_devices(struct nl_sock* nl_socket, int nl_family,
                            struct nfc_devices_struct* devices) {
  struct nl_msg* msg;
  nl_err_t ret;
  void* hdr;

LOG(ERROR) << StringPrintf("jaewan %s", __func__);
  msg = nlmsg_alloc();
  if (!msg) {
LOG(ERROR) << StringPrintf("jaewan %s failed to alloc", __func__);
    ret = -NLE_NOMEM;
    goto out;
  }

  hdr = genlmsg_put(msg, NL_AUTO_PID, NL_AUTO_SEQ, nl_family, 0,
                    NLM_F_DUMP, NFC_CMD_GET_DEVICE, NFC_GENL_VERSION);
  if (!hdr) {
LOG(ERROR) << StringPrintf("jaewan %s put fail", __func__);
    ret = -NLE_NOMEM;
    goto out;
  }

  // Note: Skip specifying protocols because there would be only one driver.
  ret = send_and_recv_msgs(nl_socket, msg, get_devices_handler, devices);

LOG(ERROR) << StringPrintf("jaewan %s done for get devices, ret=%d", __func__, ret);
out:
  nlmsg_free(msg);
  return ret;
}

nl_err_t nl_nfc_send_command(struct nl_sock* nl_socket, int nl_family,
                             uint32_t dev_idx, int cmd) {
  struct nl_msg* msg;
  nl_err_t ret;
  void* hdr;

LOG(ERROR) << StringPrintf("jaewan %s", __func__);
  msg = nlmsg_alloc();
  if (!msg) {
    ret = -NLE_NOMEM;
    goto out;
  }

  hdr = genlmsg_put(msg, NL_AUTO_PID, NL_AUTO_SEQ, nl_family, 0,
                    NLM_F_REQUEST, cmd, NFC_GENL_VERSION);
  if (!hdr) {
    ret = -NLE_NOMEM;
    goto out;
  }

  ret = nla_put_u32(msg, NFC_ATTR_DEVICE_INDEX, dev_idx);
  if (ret) {
    goto out;
  }

  ret = send_and_recv_msgs(nl_socket, msg, NULL, NULL);

LOG(ERROR) << StringPrintf("jaewan %s done, ret=%d", __func__, ret);
out:
  nlmsg_free(msg);
  return ret;
}

