#pragma once

#include <atomic>

// взаимное исключение на основе активного ожидания (spin-based)
// предполагает активное ожидание; подходит для очень коротких критических
// секций
class SpinLock {
  std::atomic_flag flag_{};

 public:
  SpinLock() = default;
  SpinLock(const SpinLock&) = delete;
  SpinLock& operator=(const SpinLock&) = delete;

  void lock();
  void unlock();
  bool try_lock();
};