#pragma once

#include <chrono>
#include <deque>
#include <mutex>
#include <condition_variable>

namespace cvd {


template<typename T>
std::function<void()> makeSafeCallback(T *obj, std::function<void(T *)> f) {
  auto weak_me = std::weak_ptr<T>(obj->shared_from_this());
  return [f, weak_me]{
    auto me = weak_me.lock();
    if (me) {
        f(me.get());
    }
  };
}

template<typename T, typename... Params>
std::function<void()> makeSafeCallback(
    T *obj, void (T::*f)(const Params&...), const Params&... params) {
  return makeSafeCallback<T>(
          obj,
          [f, params...](T *me) {
              (me->*f)(params...);
          });
}

template<typename T, typename... Params>
std::function<void()> makeSafeCallback(
      T *obj, void (T::*f)(Params...), const Params&... params) {
  return makeSafeCallback<T>(
          obj,
          [f, params...](T *me) {
              (me->*f)(params...);
          });
}

class ThreadLooper {
public:
  ThreadLooper();
  ~ThreadLooper();

  ThreadLooper(const ThreadLooper &) = delete;
  ThreadLooper &operator=(const ThreadLooper &) = delete;

  typedef std::function<void()> Callback;
  typedef int32_t Serial;

  Serial Post(Callback cb);
  Serial PostWithDelay(std::chrono::steady_clock::duration delay, Callback cb);

  // Returns true if matching event was cancelled.
  bool CancelSerial(Serial serial);

private:
  struct Event {
      std::optional<std::chrono::steady_clock::time_point> when_;
      Callback cb_;
      Serial serial_;

      bool operator<=(const Event &other) const;
  };

  std::thread looper_thread_;

  std::mutex lock_;
  std::condition_variable cond_;
  std::deque<Event> queue_;

  std::atomic<Serial> next_serial_;

  [[noreturn]] void ThreadLoop();

  void Insert(const Event &event);
};

};  // namespace cvd
