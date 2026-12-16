#pragma once

#include <condition_variable>

// паттерн монитор
// предоставляет методы lock/unlock/wait/notify, работающие с одним мьютексом
class Monitor {
  std::mutex mutex_;
  std::condition_variable cv_;

 public:
  void lock();
  void unlock();
  void wait(std::unique_lock<std::mutex>& lk);
  void notify_one();
  void notify_all();
  std::unique_lock<std::mutex> make_lock();

  template <typename Pred>
  void wait(std::unique_lock<std::mutex>& lk, Pred pred) {
    cv_.wait(lk, pred);
  }
};