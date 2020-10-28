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

#pragma once

#include <atomic>
#include <type_traits>

namespace cuttlefish {

#define ASSSERT_VALID_SHM_TYPE(T, size)                    \
  static_assert(std::is_trivial<T>() && sizeof(T) == size, \
                #T " is not trivial or has the wrong size")

// While the standard does not guarantee the representation of every atomic
// specialization to match that of the underlying types it does recommend it
// when possible. Given that atomic operations over 4 byte words are natively
// supported on all architectures targetted by Cuttlefish, this is safe:
using Atomic32 = std::atomic_uint32_t;
static_assert(sizeof(std::atomic<uint32_t>) == sizeof(uint32_t));

struct BufferRecord {
  uint32_t offset;  // relative to buffer region offset
  uint32_t len;
  uint64_t timestamp;  // only used for I/O buffers
};
ASSSERT_VALID_SHM_TYPE(BufferRecord, 16);

constexpr uint32_t AUDIO_SHM_VERSION = 1;
constexpr int CONTROL_QUEUE_SIZE = 16;
constexpr int IO_QUEUE_SIZE = 256;

template <int queue_size>
struct BufferQueueLayout {
  uint32_t buffer_off;
  uint32_t buffer_len;
  Atomic32 records_produced;
  Atomic32 records_consumed;
  BufferRecord records[queue_size];

  bool HasBufferReady() { return records_consumed - records_produced > 0; }
};

struct AudioShmLayout {
  uint32_t version;
  uint32_t jacks;
  uint32_t streams;
  uint32_t chmaps;
  BufferQueueLayout<CONTROL_QUEUE_SIZE> control_q;  // client owned
  BufferQueueLayout<CONTROL_QUEUE_SIZE> event_q;    // server owned
  BufferQueueLayout<IO_QUEUE_SIZE> tx_q;            // client owned
  BufferQueueLayout<IO_QUEUE_SIZE> rx_q;            // server owned
  uint8_t buffer_area[8];
};
ASSSERT_VALID_SHM_TYPE(AudioShmLayout, 24 + 2 * (16 + CONTROL_QUEUE_SIZE * 16) +
                                           2 * (16 + IO_QUEUE_SIZE * 16));

struct virtio_snd_hdr {
  uint32_t code;
};
ASSSERT_VALID_SHM_TYPE(virtio_snd_hdr, 4);

struct virtio_snd_query_info {
  struct virtio_snd_hdr hdr;
  uint32_t start_id;
  uint32_t count;
  uint32_t size;  // unused
};
ASSSERT_VALID_SHM_TYPE(virtio_snd_query_info, 16);

struct virtio_snd_info {
  uint32_t hda_fn_nid;
};
ASSSERT_VALID_SHM_TYPE(virtio_snd_info, 4);

struct virtio_snd_pcm_info {
  struct virtio_snd_info hdr;
  uint32_t features; /* 1 << VIRTIO_SND_PCM_F_XXX */
  uint64_t formats;  /* 1 << VIRTIO_SND_PCM_FMT_XXX */
  uint64_t rates;    /* 1 << VIRTIO_SND_PCM_RATE_XXX */
  uint8_t direction;
  uint8_t channels_min;
  uint8_t channels_max;

  uint8_t padding[5];
};
ASSSERT_VALID_SHM_TYPE(virtio_snd_pcm_info, 32);

struct virtio_snd_pcm_hdr {
  struct virtio_snd_hdr hdr;
  uint32_t stream_id;
};

struct virtio_snd_pcm_set_params {
  struct virtio_snd_pcm_hdr hdr;
  uint32_t buffer_bytes;
  uint32_t period_bytes;
  uint32_t features; /* 1 << VIRTIO_SND_PCM_F_XXX */
  uint8_t channels;
  uint8_t format;
  uint8_t rate;
  uint8_t padding;
};
ASSSERT_VALID_SHM_TYPE(virtio_snd_pcm_set_params, 24);

struct virtio_snd_pcm_xfer {
  uint32_t stream_id;
};
ASSSERT_VALID_SHM_TYPE(virtio_snd_pcm_xfer, 4);

struct virtio_snd_pcm_status {
  uint32_t status;
  uint32_t latency_bytes;
};
ASSSERT_VALID_SHM_TYPE(virtio_snd_pcm_status, 8);

// The virtio-snd spec states that the device must tell the driver how much of
// the buffer it used. In virtio that's done through the 'used descriptor' in
// the virtqueue. We just use an extra parameter here because our queues don't
// support returning that info.
struct extended_virtio_snd_pcm_status : public virtio_snd_pcm_status {
  uint32_t len;
};
ASSSERT_VALID_SHM_TYPE(extended_virtio_snd_pcm_status, 12);

}  // namespace cuttlefish