#include "sync/spin_wait.hpp"

#include <chrono>
#include <thread>

void SpinWait::wait() {
  if (spins_ < yield_threshold_) {
  } else if (spins_ < sleep_threshold_) {
    std::this_thread::yield();
  } else {
    std::this_thread::sleep_for(std::chrono::microseconds(1));
  }
  ++spins_;
}

void SpinWait::reset() { spins_ = 0; }
int SpinWait::spins() const { return spins_; }