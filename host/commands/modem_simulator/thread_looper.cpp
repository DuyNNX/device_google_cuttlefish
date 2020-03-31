

#include <thread>
#include <optional>
#include <gflags/gflags.h>
#include <android-base/logging.h>

#include "thread_looper.h"


namespace cvd {



ThreadLooper::ThreadLooper()
  : next_serial_(1) {
  LOG(INFO) << "ThreadLooper";
  looper_thread_ = std::thread([this]() { ThreadLoop(); });
}

ThreadLooper::~ThreadLooper() {
  LOG(INFO) << "~ThreadLooper";
}

bool ThreadLooper::Event::operator<=(const Event &other) const {
  if (when_) {
    if (other.when_) {
      return when_ <= other.when_;
    }

    return false;
  }

  if (other.when_) {
    return true;
  }

  // This ensures that two events posted without a trigger time are queued in
  // the order they were post()ed in.
  return true;
}

ThreadLooper::Serial ThreadLooper::Post(Callback cb) {
  CHECK(cb != nullptr);

  auto serial = next_serial_++;
  Insert({ std::nullopt, cb, serial });

  return serial;
}

ThreadLooper::Serial ThreadLooper::PostWithDelay(
        std::chrono::steady_clock::duration delay, Callback cb) {
  CHECK(cb != nullptr);

  auto serial = next_serial_++;
  Insert({ std::chrono::steady_clock::now() + delay, cb, serial });

  return serial;
}

bool ThreadLooper::CancelSerial(Serial serial) {
  std::lock_guard<std::mutex> autolock(lock_);

  bool found = false;
  for (auto it = queue_.begin(); it != queue_.end(); ++it) {
    if (it->serial_ == serial) {
      queue_.erase(it);
      cond_.notify_all();

      found = true;
      break;
    }
  }

  return found;
}

void ThreadLooper::Insert(const Event &event) {
  std::lock_guard<std::mutex> autolock(lock_);

  auto it = queue_.begin();
  while (it != queue_.end() && *it <= event) {
    ++it;
  }

  queue_.insert(it, event);
  cond_.notify_all();
}

void ThreadLooper::ThreadLoop() {
  for (;;) {
    Callback cb;
    {
      LOG(INFO) << "RunLoop";
      std::unique_lock<std::mutex> lock(lock_);
      do {
        while (queue_.empty()) {
            cond_.wait(lock);
        }

        /*
         * For post, when_ is std::nullopt
         * For postAndDelay, when_ is the time when calling cb
         */
        if (queue_.front().when_) {
          auto status = std::cv_status::no_timeout;
          while (!queue_.empty() && status == std::cv_status::no_timeout) {
            // calculate the remaining time of waiting
            auto duration =
                *queue_.front().when_ - std::chrono::steady_clock::now();
            auto durationMs =
                std::chrono::duration_cast<std::chrono::milliseconds>(duration);
            // timeout or post or cancel
            status = cond_.wait_for(lock, durationMs);
          }
        }
      } while (queue_.empty());  // may cancel

      cb = queue_.front().cb_;
      queue_.pop_front();
    }

    cb();
  }
}

};  // namesapce cvd

