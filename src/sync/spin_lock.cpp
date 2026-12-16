#include "sync/spin_lock.hpp"

void SpinLock::lock() {
  while (flag_.test_and_set(std::memory_order_acquire)) {
  }
}

void SpinLock::unlock() { flag_.clear(std::memory_order_release); }

bool SpinLock::try_lock() {
  return !flag_.test_and_set(std::memory_order_acquire);
}