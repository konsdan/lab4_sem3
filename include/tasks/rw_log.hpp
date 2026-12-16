#pragma once

#include <chrono>
#include <mutex>
#include <string>
#include <vector>

enum class RwEvent { Enter, Exit, Wait, Wake };

struct RwLogRecord {
  double time_ms = 0.0;
  RwEvent event = RwEvent::Enter;
  char kind = 'R';  // R или W
  int id = 0;
  int active_readers = 0;
  int active_writers = 0;
};

// потокобезопасный лог событий
class RwEventLog {
  std::mutex mutex_;
  std::chrono::steady_clock::time_point start_{};
  std::vector<RwLogRecord> records_;
  int limit_ = 0;  // 0 = unlimited
  bool log_wait_ = true;
  int dropped_ = 0;

 public:
  RwEventLog() = default;

  void configure(int limit, bool log_wait);
  void start();
  void record(RwEvent ev, char kind, int id, int active_readers,
              int active_writers);

  std::vector<RwLogRecord> snapshot() const;
  int dropped() const;
  bool wait_enabled() const;
};