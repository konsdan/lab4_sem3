#include "sync/monitor.hpp"

void Monitor::lock() { mutex_.lock(); }
void Monitor::unlock() { mutex_.unlock(); }
void Monitor::wait(std::unique_lock<std::mutex>& lk) { cv_.wait(lk); }
void Monitor::notify_one() { cv_.notify_one(); }
void Monitor::notify_all() { cv_.notify_all(); }

std::unique_lock<std::mutex> Monitor::make_lock() {
  return std::unique_lock<std::mutex>(mutex_);
}