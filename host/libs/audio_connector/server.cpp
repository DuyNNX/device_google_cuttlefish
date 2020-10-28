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

#include "host/libs/audio_connector/server.h"

#include <android-base/logging.h>

namespace cuttlefish {

namespace {

template <typename T>
class Buffer {
 public:
  Buffer(std::atomic<uint32_t>& buffers_consumed, T* ptr)
      : buffers_consumed_(buffers_consumed), ptr_(ptr) {}
  Buffer(Buffer<T>&& other)
      : buffers_consumed_(other.buffers_consumed_), ptr_(other.ptr_) {
    other.ptr_ = nullptr;
  }
  Buffer(const Buffer<T>&) = delete;
  Buffer<T>& operator=(const Buffer<T>&) = delete;

  ~Buffer() {
    if (!ptr_) {
      return;
    }
    buffers_consumed_++;
  }

  T* get() { return ptr_; }
  T* operator->() { return ptr_; }
  const T* operator->() const { return ptr_; }

  template <typename S>
  Buffer<S> Into() {
    Buffer<S> other(buffers_consumed_, reinterpret_cast<S*>(ptr_));
    ptr_ = nullptr;
    return std::move(other);
  }

 private:
  std::atomic<uint32_t>& buffers_consumed_;
  T* ptr_ = nullptr;
};

template <int queue_size>
bool HasBuffers(const BufferQueueLayout<queue_size>& queue,
                uint32_t count = 1) {
  return queue.records_produced - queue.records_consumed >= count;
}

template <typename T, int queue_size>
Buffer<T> GetIthAvailableBuffer(AudioShmLayout* shm,
                                BufferQueueLayout<queue_size>& queue,
                                uint32_t i = 0, int object_count = 1) {
  // Ensure the buffer is available
  CHECK(HasBuffers(queue, i + 1))
      << "The queue doesn't have enough buffers to get " << (i + 1);

  auto record = queue.records[(queue.records_consumed + i) % queue_size];

  // Ensure the buffer is of the requested size
  CHECK(record.len >= object_count * sizeof(T))
      << "Received a buffer smaller than the structure it should hold: "
         "received="
      << record.len << ", expected=" << (object_count * sizeof(T));

  // Ensure the buffer fits in the buffer area
  CHECK(record.offset < queue.buffer_len &&
        // subtract offset from buffer_len instead of adding offset to len to
        // avoid the wrong result due to overflow
        queue.buffer_len - record.offset >= record.len)
      << "Found a buffer that doesn't fit the buffer area: off="
      << record.offset << ", len=" << record.len
      << ", buffer_area_len=" << queue.buffer_len;

  return Buffer<T>(queue.records_consumed,
                   reinterpret_cast<T*>(shm->buffer_area + queue.buffer_off +
                                        record.offset));
}

// Adds a buffer to the queue if there is enough space, returns false if it
// fails.
template <int queue_size>
bool ProduceBuffer(BufferQueueLayout<queue_size>& queue, BufferRecord record) {
  if (queue.records_produced - queue.records_consumed >= queue_size) {
    return false;
  }

  queue.records[queue.records_produced % queue_size] = record;
  queue.records_produced++;

  return true;
}

void PopulateShm(AudioShmLayout* shm, size_t controlq_buffer_len,
                 size_t eventq_buffer_len, size_t txq_buffer_len,
                 size_t rxq_buffer_len) {
  shm->version = AUDIO_SHM_VERSION;

  shm->control_q.buffer_off = 0;
  shm->control_q.buffer_len = controlq_buffer_len;

  shm->event_q.buffer_off = controlq_buffer_len;
  shm->event_q.buffer_len = eventq_buffer_len;

  shm->tx_q.buffer_off = controlq_buffer_len + eventq_buffer_len;
  shm->tx_q.buffer_len = txq_buffer_len;

  shm->rx_q.buffer_off =
      controlq_buffer_len + eventq_buffer_len + txq_buffer_len;
  shm->rx_q.buffer_len = rxq_buffer_len;

  // The remaining fields are initialized to 0 by ftruncate()
}

}  // namespace

/* static */
std::unique_ptr<AudioServer> AudioServer::Create(size_t controlq_buffer_len,
                                                 size_t eventq_buffer_len,
                                                 size_t txq_buffer_len,
                                                 size_t rxq_buffer_len) {
  auto buffer_area_size =
      controlq_buffer_len + eventq_buffer_len + txq_buffer_len + rxq_buffer_len;
  // Create shm fd
  auto shm_fd = SharedFD::MemfdCreate("audio_server_shm", 0);
  if (!shm_fd->IsOpen()) {
    LOG(FATAL) << "Unable to allocate shm for audio server: "
               << shm_fd->StrError();
    return nullptr;
  }
  // truncate to appropriate size
  auto shm_size = sizeof(AudioShmLayout) + buffer_area_size -
                  sizeof(AudioShmLayout().buffer_area);
  auto truncate_ret = shm_fd->Truncate(shm_size);
  if (truncate_ret != 0) {
    LOG(FATAL) << "Unable to resize audio shm to " << shm_size
               << " bytes: " << shm_fd->StrError();
    return nullptr;
  }
  // Create event fds, make the client one non-blocking to avoid blocking
  // the server when notifying the client.
  auto client_notifications_fd =
      SharedFD::Event(0, EFD_NONBLOCK);
  if (!client_notifications_fd->IsOpen()) {
    LOG(FATAL) << "Unable to create client event fd: "
               << client_notifications_fd->StrError();
    return nullptr;
  }
  auto server_notifications_fd = SharedFD::Event();
  if (!server_notifications_fd->IsOpen()) {
    LOG(FATAL) << "Unable to create server event fd: "
               << server_notifications_fd->StrError();
    return nullptr;
  }

  // mmap last as it doesn't clean itself up like the eventfds.
  auto mmap_res =
      shm_fd->MMap(NULL /* addr */, shm_size, PROT_READ | PROT_WRITE,
                   MAP_SHARED, 0 /*offset*/);
  if (mmap_res == MAP_FAILED) {
    LOG(FATAL) << "Unable to memory map audio server shm: "
               << shm_fd->StrError();
    return nullptr;
  }
  auto shm = reinterpret_cast<AudioShmLayout*>(mmap_res);
  PopulateShm(shm, controlq_buffer_len, eventq_buffer_len, txq_buffer_len,
              rxq_buffer_len);
  return std::unique_ptr<AudioServer>(new AudioServer(
      shm, shm_size, shm_fd, server_notifications_fd, client_notifications_fd));
}

AudioServer::~AudioServer() { munmap(shm_, shm_size_); }

void AudioServer::SetNumJacks(uint32_t count) { shm_->jacks = count; }
void AudioServer::SetNumStreams(uint32_t count) { shm_->streams = count; }
void AudioServer::SetNumChmaps(uint32_t count) { shm_->chmaps = count; }

bool AudioServer::WithCommand(std::function<void(Command&)> callback) {
  auto& controlq = shm_->control_q;
  if (!HasBuffers(controlq)) {
    return false;
  }

  {
    auto cmd_hdr = GetIthAvailableBuffer<const virtio_snd_hdr>(shm_, controlq);

    switch (cmd_hdr->code) {
      case static_cast<uint32_t>(CommandType::JackInfo): {
        LOG(FATAL) << "Unsupported command type: JackInfo";
        break;
      }
      case static_cast<uint32_t>(CommandType::JackRemap): {
        LOG(FATAL) << "Unsupported command type: JackRemap";
        break;
      }
      case static_cast<uint32_t>(CommandType::StreamInfo): {
        LOG(VERBOSE) << "Command received: StreamInfo";
        auto cmd_buffer = cmd_hdr.Into<const virtio_snd_query_info>();
        auto pcm_info = GetIthAvailableBuffer<virtio_snd_pcm_info>(
            shm_, controlq, 1, cmd_buffer->count);
        StreamInfoCommand cmd(cmd_buffer.get(), pcm_info.get());
        callback(cmd);
        break;
      }

      case static_cast<uint32_t>(CommandType::StreamSetParams): {
        LOG(VERBOSE) << "Command received: StreamSetParams";
        auto cmd_buffer = cmd_hdr.Into<const virtio_snd_pcm_set_params>();
        StreamSetParamsCommand cmd(
            cmd_buffer->hdr.stream_id, cmd_buffer->buffer_bytes,
            cmd_buffer->period_bytes, cmd_buffer->features,
            cmd_buffer->channels, cmd_buffer->format, cmd_buffer->rate);
        callback(cmd);
        break;
      }
      case static_cast<uint32_t>(CommandType::StreamPrepare): {
        LOG(VERBOSE) << "Command received: StreamPrepare";
        auto cmd_buffer = cmd_hdr.Into<const virtio_snd_pcm_hdr>();
        StreamControlCommand cmd(CommandType::StreamPrepare,
                                 cmd_buffer->stream_id);
        callback(cmd);
        break;
      }
      case static_cast<uint32_t>(CommandType::StreamRelease): {
        LOG(VERBOSE) << "Command received: StreamRelease";
        auto cmd_buffer = cmd_hdr.Into<const virtio_snd_pcm_hdr>();
        StreamControlCommand cmd(CommandType::StreamRelease,
                                 cmd_buffer->stream_id);
        callback(cmd);
        break;
      }
      case static_cast<uint32_t>(CommandType::StreamStart): {
        LOG(VERBOSE) << "Command received: StreamStart";
        auto cmd_buffer = cmd_hdr.Into<const virtio_snd_pcm_hdr>();
        StreamControlCommand cmd(CommandType::StreamStart,
                                 cmd_buffer->stream_id);
        callback(cmd);
        break;
      }
      case static_cast<uint32_t>(CommandType::StreamStop): {
        LOG(VERBOSE) << "Command received: StreamStop";
        auto cmd_buffer = cmd_hdr.Into<const virtio_snd_pcm_hdr>();
        StreamControlCommand cmd(CommandType::StreamStop,
                                 cmd_buffer->stream_id);
        callback(cmd);
        break;
      }
      case static_cast<uint32_t>(CommandType::ChannelMapInfo): {
        LOG(FATAL) << "Unsupported command type: ChannelMapInfo";
        break;
      }
      default:
        LOG(FATAL) << "Unknown command: " << cmd_hdr->code;
        break;
    }
  }  // These braces make sure all buffers are released before notifying.

  NotifyClient();
  return true;
}

bool AudioServer::WithTxBuffer(std::function<void(TxBuffer&)> callback) {
  auto& tx_queue = shm_->tx_q;
  if (!HasBuffers(tx_queue)) {
    return false;
  }

  {
    auto header = GetIthAvailableBuffer<virtio_snd_pcm_xfer>(shm_, tx_queue);
    // TODO the size of the buffers depends on the parameters set by the client
    // for the specific stream.
    auto buffer = GetIthAvailableBuffer<uint8_t>(shm_, tx_queue, 1, 512);
    auto status = GetIthAvailableBuffer<extended_virtio_snd_pcm_status>(
        shm_, tx_queue, 2);
    TxBuffer tx_buffer(header.get(), buffer.get(), status.get());
    callback(tx_buffer);
  }  // These braces make sure all buffers are released before notifying.

  NotifyClient();
  return true;
}

bool AudioServer::SendRxBuffer(/*TODO*/) {
  // TODO
  return false;
}
bool AudioServer::SendEvent(/*TODO*/) {
  // TODO
  return false;
}

void AudioServer::AwaitEvent() {
  eventfd_t evt;
  // ignore the return value, we just want to be notified
  (void)server_event_fd_->EventfdRead(&evt);
}

void AudioServer::NotifyClient() { (void)client_event_fd_->EventfdWrite(1); }
}  // namespace cuttlefish