/*
 * Copyright (C) 2021 The Android Open Source Project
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

#include <android-base/logging.h>
#include <android-base/properties.h>
#include <android-base/stringprintf.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <string.h>
#include <unistd.h>

#include "Cf_hal_api.h"
#include "Cf_virtual_nci.h"
#include "hardware_nfc.h"

#define POLL_BUF_SIZE 256

using android::base::StringPrintf;

bool hal_opened = false;
bool dbg_logging = false;
pthread_mutex_t hmutex = PTHREAD_MUTEX_INITIALIZER;
nfc_stack_callback_t* e_cback;
nfc_stack_data_callback_t* d_cback;

static struct aidl_callback_param_struct {
  nfc_event_t event = -1;
  nfc_status_t event_status = -1;

  uint16_t data_len = 0;
  uint8_t* p_data = NULL;
};

static struct aidl_callback_struct {
  pthread_mutex_t mutex;
  pthread_cond_t cond;
  pthread_t thr;
  int event_pending;
  int stop_thread;
  int thread_running;
  struct aidl_callback_param_struct param;
} aidl_callback_data;

static struct aidl_poll_struct {
  pthread_t thr;
  volatile int thread_running;
  int control_pipe[2];
} aidl_poll_data;

static void aidl_callback_notify(struct aidl_callback_param_struct& param) {
  if (param.event >= 0 && param.event_status >= 0) {
    LOG(INFO) << StringPrintf("%s event %hhx status %hhx", __func__,
                              param.event,
                              param.event_status);
    e_cback(param.event, param.event_status);
  }
  if (param.data_len > 0) {
    LOG(INFO) << StringPrintf("%s param len %d", __func__, param.data_len);
    d_cback(param.data_len, param.p_data);
    delete[] param.p_data;
  }
}

static void* aidl_callback_thread_fct(void* arg) {
  int ret;
  struct aidl_callback_struct* pcb_data = (struct aidl_callback_struct*)arg;

  ret = pthread_mutex_lock(&pcb_data->mutex);
  if (ret != 0) {
    LOG(ERROR) << StringPrintf("%s pthread_mutex_lock failed", __func__);
    goto error;
  }

  do {
    if (pcb_data->event_pending == 0) {
      ret = pthread_cond_wait(&pcb_data->cond, &pcb_data->mutex);
      if (ret != 0) {
        LOG(ERROR) << StringPrintf("%s pthread_cond_wait failed", __func__);
        break;
      }
    }

    if (pcb_data->event_pending) {
      struct aidl_callback_param_struct param = pcb_data->param;

      int ending = pcb_data->stop_thread;
      pcb_data->event_pending = 0;
      ret = pthread_cond_signal(&pcb_data->cond);
      if (ret != 0) {
        LOG(ERROR) << StringPrintf("%s pthread_cond_signal failed", __func__);
        break;
      }
      if (ending) {
        pcb_data->thread_running = 0;
      }
      ret = pthread_mutex_unlock(&pcb_data->mutex);
      if (ret != 0) {
        LOG(ERROR) << StringPrintf("%s pthread_mutex_unlock failed", __func__);
      }

      aidl_callback_notify(param);

      usleep(50000);
      if (ending) {
        return NULL;
      }
      ret = pthread_mutex_lock(&pcb_data->mutex);
      if (ret != 0) {
        LOG(ERROR) << StringPrintf("%s pthread_mutex_lock failed", __func__);
        goto error;
      }
    }
  } while (pcb_data->stop_thread == 0 || pcb_data->event_pending);

  ret = pthread_mutex_unlock(&pcb_data->mutex);
  if (ret != 0) {
    LOG(ERROR) << StringPrintf("%s pthread_mutex_unlock failed", __func__);
  }

error:
  pcb_data->thread_running = 0;
  return NULL;
}

static int aidl_callback_thread_start() {
  int ret;
  LOG(INFO) << StringPrintf("%s", __func__);

  memset(&aidl_callback_data, 0, sizeof(aidl_callback_data));

  ret = pthread_mutex_init(&aidl_callback_data.mutex, NULL);
  if (ret != 0) {
    LOG(ERROR) << StringPrintf("%s pthread_mutex_init failed", __func__);
    return ret;
  }

  ret = pthread_cond_init(&aidl_callback_data.cond, NULL);
  if (ret != 0) {
    LOG(ERROR) << StringPrintf("%s pthread_cond_init failed", __func__);
    return ret;
  }

  aidl_callback_data.thread_running = 1;

  ret = pthread_create(&aidl_callback_data.thr, NULL, aidl_callback_thread_fct,
                       &aidl_callback_data);
  if (ret != 0) {
    LOG(ERROR) << StringPrintf("%s pthread_create failed", __func__);
    aidl_callback_data.thread_running = 0;
    return ret;
  }

  return 0;
}

static int aidl_callback_thread_end() {
  LOG(INFO) << StringPrintf("%s", __func__);
  if (aidl_callback_data.thread_running != 0) {
    int ret;

    ret = pthread_mutex_lock(&aidl_callback_data.mutex);
    if (ret != 0) {
      LOG(ERROR) << StringPrintf("%s pthread_mutex_lock failed", __func__);
      return ret;
    }

    aidl_callback_data.stop_thread = 1;

    // Wait for the thread to have no event pending
    while (aidl_callback_data.thread_running &&
           aidl_callback_data.event_pending) {
      ret = pthread_cond_signal(&aidl_callback_data.cond);
      if (ret != 0) {
        LOG(ERROR) << StringPrintf("%s pthread_cond_signal failed", __func__);
        return ret;
      }
      ret = pthread_cond_wait(&aidl_callback_data.cond,
                              &aidl_callback_data.mutex);
      if (ret != 0) {
        LOG(ERROR) << StringPrintf("%s pthread_cond_wait failed", __func__);
        break;
      }
    }

    ret = pthread_mutex_unlock(&aidl_callback_data.mutex);
    if (ret != 0) {
      LOG(ERROR) << StringPrintf("%s pthread_mutex_unlock failed", __func__);
      return ret;
    }

    ret = pthread_cond_signal(&aidl_callback_data.cond);
    if (ret != 0) {
      LOG(ERROR) << StringPrintf("%s pthread_cond_signal failed", __func__);
      return ret;
    }

    ret = pthread_detach(aidl_callback_data.thr);
    if (ret != 0) {
      LOG(ERROR) << StringPrintf("%s pthread_detach failed", __func__);
      return ret;
    }
  }
  return 0;
}

static void aidl_callback_post(struct aidl_callback_param_struct& param) {
  int ret;

  if (pthread_equal(pthread_self(), aidl_callback_data.thr)) {
    aidl_callback_notify(param);
    return;
  }

  ret = pthread_mutex_lock(&aidl_callback_data.mutex);
  if (ret != 0) {
    LOG(ERROR) << StringPrintf("%s pthread_mutex_lock failed", __func__);
    return;
  }

  if (aidl_callback_data.thread_running == 0) {
    (void)pthread_mutex_unlock(&aidl_callback_data.mutex);
    LOG(ERROR) << StringPrintf("%s thread is not running", __func__);
    aidl_callback_notify(param);
    return;
  }

  while (aidl_callback_data.event_pending) {
    ret =
        pthread_cond_wait(&aidl_callback_data.cond, &aidl_callback_data.mutex);
    if (ret != 0) {
      LOG(ERROR) << StringPrintf("%s pthread_cond_wait failed", __func__);
      return;
    }
  }

  aidl_callback_data.event_pending = 1;
  aidl_callback_data.param = param;

  ret = pthread_mutex_unlock(&aidl_callback_data.mutex);
  if (ret != 0) {
    LOG(ERROR) << StringPrintf("%s pthread_mutex_unlock failed", __func__);
    return;
  }

  ret = pthread_cond_signal(&aidl_callback_data.cond);
  if (ret != 0) {
    LOG(ERROR) << StringPrintf("%s pthread_cond_signal failed", __func__);
    return;
  }
}

static void aidl_callback_post(nfc_event_t event, nfc_status_t event_status) {
  struct aidl_callback_param_struct param {
    .event = event,
    .event_status = event_status
  };
  aidl_callback_post(param);
}

static void aidl_callback_post(uint16_t data_len, uint8_t* p_data) {
  struct aidl_callback_param_struct param {
    .data_len = data_len,
    .p_data = p_data,
  };
  aidl_callback_post(param);
}

static void* aidl_poll_thread_fct(void* arg) {
  nl_err_t ret;
  struct aidl_poll_struct* p_data = (struct aidl_poll_struct*)arg;
  int control_fd = p_data->control_pipe[1];
  uint8_t* p_buf = NULL;
  uint16_t buf_len = 0;

  while (true) {
    buf_len = POLL_BUF_SIZE;
    p_buf = new uint8_t[POLL_BUF_SIZE];
    LOG(ERROR) << StringPrintf("jaewan.poll wait..  ret=%d, buf_len=%d", ret, buf_len);
    ret = Cf_virtual_nci_poll_for_data(control_fd, &buf_len, p_buf);
    LOG(ERROR) << StringPrintf("jaewan.polled.. -- ret=%d, buf_len=%d", ret, buf_len);
    if (ret) {
      LOG(ERROR) << StringPrintf("%s failed to poll", __func__);
      break;
    }
    if (buf_len == 0) {
      // Exit normally via control_fd.
      break;
    }

    // p_buf will be freed inside.
    aidl_callback_post(buf_len, p_buf);
  }

  if (p_buf) {
    delete[] p_buf;
    p_buf = NULL;
  }

  p_data->thread_running = 0;
  return NULL;
}

static int aidl_poll_thread_start() {
  int ret;
  LOG(INFO) << StringPrintf("%s", __func__);

  memset(&aidl_poll_data, 0, sizeof(aidl_poll_data));

  ret = pipe2(aidl_poll_data.control_pipe, O_CLOEXEC);

  aidl_poll_data.thread_running = 1;

  ret = pthread_create(&aidl_poll_data.thr, NULL, aidl_poll_thread_fct,
      &aidl_poll_data);
  if (ret != 0) {
    LOG(ERROR) << StringPrintf("%s pthread_create failed", __func__);
    aidl_poll_data.thread_running = 0;
    return ret;
  }

  return 0;
}

static int aidl_poll_thread_end() {
  LOG(INFO) << StringPrintf("%s", __func__);

  if (!aidl_poll_data.thread_running) {
    return 0;
  }

  uint8_t stop = 1;
  write(aidl_poll_data.control_pipe[0], &stop, sizeof(stop));

  int ret = pthread_detach(aidl_poll_data.thr);
  if (ret != 0) {
    LOG(ERROR) << StringPrintf("%s pthread_detach failed", __func__);
    return ret;
  }
  return ret;
}

int Cf_hal_open(nfc_stack_callback_t* p_cback,
                nfc_stack_data_callback_t* p_data_cback) {
  LOG(INFO) << StringPrintf("%s", __func__);
  pthread_mutex_lock(&hmutex);
  if (hal_opened) {
    // already opened, close then open again
    LOG(INFO) << StringPrintf("%s close and open again", __func__);
    if (aidl_callback_data.thread_running && aidl_callback_thread_end() != 0) {
      goto error;
    }
    if (aidl_poll_data.thread_running && aidl_poll_thread_end()) {
      goto error;
    }
    hal_opened = false;
  }
  e_cback = p_cback;
  d_cback = p_data_cback;

  if ((hal_opened || !aidl_callback_data.thread_running) &&
      (aidl_callback_thread_start() != 0) || aidl_poll_thread_start()) {
    goto error;
  }

  if (Cf_virtual_nci_open()) {
    goto error;
  }
  // Linux's NFC subsystem expects NCI cmd/resp for turn on NFC device
  // with NFC_CMD_DEV_UP, but Android NFC stack only them after
  // HAL_NFC_OPEN_CPLT_EVT is notified.
  // So create a thread to invoke NFC_CMD_DEV_UP.
  Cf_virtual_nci_request_dev_up();

  hal_opened = true;
  aidl_callback_post(HAL_NFC_OPEN_CPLT_EVT, HAL_NFC_STATUS_OK);
  pthread_mutex_unlock(&hmutex);
  LOG(INFO) << StringPrintf("%s success", __func__);
  return 0;

error:
  LOG(INFO) << StringPrintf("%s failed", __func__);
  aidl_callback_post(HAL_NFC_OPEN_CPLT_EVT, HAL_NFC_STATUS_FAILED);
  pthread_mutex_unlock(&hmutex);
  return -1;
}

int Cf_hal_write(uint16_t data_len, const uint8_t* p_data) {
  LOG(INFO) << StringPrintf("jaewan -- %s", __func__);
  if (!hal_opened) return -1;
  nl_err_t ret = Cf_virtual_nci_write(data_len, p_data);
  return ret ? -1 : 0;
}

int Cf_hal_core_initialized() {
  LOG(INFO) << StringPrintf("jaewan -- %s", __func__);
  if (!hal_opened) return -1;
  pthread_mutex_lock(&hmutex);
  aidl_callback_post(HAL_NFC_POST_INIT_CPLT_EVT, HAL_NFC_STATUS_OK);
  pthread_mutex_unlock(&hmutex);
  return 0;
}

int Cf_hal_pre_discover() {
  if (!hal_opened) return -1;
  pthread_mutex_lock(&hmutex);
  aidl_callback_post(HAL_NFC_PRE_DISCOVER_CPLT_EVT, HAL_NFC_STATUS_OK);
  pthread_mutex_unlock(&hmutex);
  return 0;
}

int Cf_hal_close() {
  LOG(INFO) << StringPrintf("%s", __func__);
  if (!hal_opened) return -1;
  pthread_mutex_lock(&hmutex);
  hal_opened = false;
  Cf_virtual_nci_close();
  aidl_callback_post(HAL_NFC_CLOSE_CPLT_EVT, HAL_NFC_STATUS_OK);
  if (aidl_callback_data.thread_running && aidl_callback_thread_end() != 0) {
    goto error;
  }
  if (aidl_poll_data.thread_running && aidl_poll_thread_end()) {
    goto error;
  }
  pthread_mutex_unlock(&hmutex);
  return 0;

error:
  LOG(ERROR) << StringPrintf("%s thread end failed", __func__);
  pthread_mutex_unlock(&hmutex);
  return -1;
}

int Cf_hal_close_off() {
  LOG(INFO) << StringPrintf("%s", __func__);
  if (!hal_opened) return -1;
  pthread_mutex_lock(&hmutex);
  hal_opened = false;
  Cf_virtual_nci_close();
  aidl_callback_post(HAL_NFC_CLOSE_CPLT_EVT, HAL_NFC_STATUS_OK);
  if (aidl_callback_data.thread_running && aidl_callback_thread_end() != 0) {
    LOG(ERROR) << StringPrintf("%s thread end failed", __func__);
    pthread_mutex_unlock(&hmutex);
    return -1;
  }
  pthread_mutex_unlock(&hmutex);
  return 0;
}

int Cf_hal_power_cycle() {
  if (!hal_opened) return -1;
  pthread_mutex_lock(&hmutex);
  aidl_callback_post(HAL_NFC_OPEN_CPLT_EVT, HAL_NFC_STATUS_OK);
  pthread_mutex_unlock(&hmutex);
  return 0;
}

void Cf_hal_factoryReset() {}
void Cf_hal_getConfig(NfcConfig& config) {
  // TODO: read config from /vendor/etc/libnfc-hal-cf.conf
  memset(&config, 0x00, sizeof(NfcConfig));
  config.nfaPollBailOutMode = 1;
  config.maxIsoDepTransceiveLength = 0xFEFF;
  config.defaultOffHostRoute = 0x81;
  config.defaultOffHostRouteFelica = 0x81;
  config.defaultSystemCodeRoute = 0x00;
  config.defaultSystemCodePowerState = 0x3B;
  config.defaultRoute = 0x00;
  config.offHostRouteUicc.resize(1);
  config.offHostRouteUicc[0] = 0x81;
  config.offHostRouteEse.resize(1);
  config.offHostRouteEse[0] = 0x81;
  config.defaultIsoDepRoute = 0x81;
}

void Cf_hal_setVerboseLogging(bool enable) { dbg_logging = enable; }

bool Cf_hal_getVerboseLogging() { return dbg_logging; }
