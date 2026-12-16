#include "sync/semaphore.hpp"

Semaphore::Semaphore(int initial) : count_(initial) {}

void Semaphore::acquire() {
  std::unique_lock<std::mutex> lk(mutex_);
  cv_.wait(lk, [this] { return count_ > 0; });
  --count_;
}

void Semaphore::release() {
  {
    std::lock_guard<std::mutex> lk(mutex_);
    ++count_;
  }
  cv_.notify_one();
}

int Semaphore::count() const {
  std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(mutex_));
  return count_;
}