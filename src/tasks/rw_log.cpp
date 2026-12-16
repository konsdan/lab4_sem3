#include "tasks/rw_log.hpp"

void RwEventLog::configure(int limit, bool log_wait) {
  std::lock_guard<std::mutex> lk(mutex_);
  limit_ = limit;
  log_wait_ = log_wait;
}

void RwEventLog::start() {
  std::lock_guard<std::mutex> lk(mutex_);
  start_ = std::chrono::steady_clock::now();
  records_.clear();
  dropped_ = 0;
}

void RwEventLog::record(RwEvent ev, char kind, int id, int active_readers,
                        int active_writers) {
  std::lock_guard<std::mutex> lk(mutex_);
  if (!log_wait_ && (ev == RwEvent::Wait || ev == RwEvent::Wake)) return;

  if (limit_ > 0 && static_cast<int>(records_.size()) >= limit_) {
    ++dropped_;
    return;
  }
  RwLogRecord r;
  const auto now = std::chrono::steady_clock::now();
  r.time_ms = std::chrono::duration<double, std::milli>(now - start_).count();
  r.event = ev;
  r.kind = kind;
  r.id = id;
  r.active_readers = active_readers;
  r.active_writers = active_writers;
  records_.push_back(r);
}

std::vector<RwLogRecord> RwEventLog::snapshot() const {
  std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(mutex_));
  return records_;
}

int RwEventLog::dropped() const {
  std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(mutex_));
  return dropped_;
}

bool RwEventLog::wait_enabled() const {
  std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(mutex_));
  return log_wait_;
}