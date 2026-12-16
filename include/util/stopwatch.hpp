#pragma once

#include <chrono>

// измеряет реальное время выполнения участка кода
// start/stop/reset, затем считывание elapsed_ms или elapsed_us
class StopWatch {
  using Clock = std::chrono::steady_clock;

  Clock::time_point start_time_{};
  Clock::time_point stop_time_{};
  bool running_ = false;

 public:
  StopWatch() = default;

  void start();
  void stop();
  void reset();
  double elapsed_ms() const;
  double elapsed_us() const;
  bool is_running() const;
};