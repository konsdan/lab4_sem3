#include "tasks/readers_writers.hpp"

ReadersWriters::ReadersWriters(RwPriority priority, RwEventLog* log)
    : priority_(priority), log_(log) {}

void ReadersWriters::set_log(RwEventLog* log) {
  std::lock_guard<std::mutex> lk(mutex_);
  log_ = log;
}

void ReadersWriters::read_lock(int id) {
  {
    std::unique_lock<std::mutex> lk(mutex_);
    ++waiting_readers_;
    bool need_wait = false;
    if (priority_ == RwPriority::Readers) {
      need_wait = writer_active_;
    } else {
      need_wait = writer_active_ || waiting_writers_ > 0;
    }
    if (need_wait && log_) {
      log_->record(RwEvent::Wait, 'R', id, active_readers_,
                   writer_active_ ? 1 : 0);
    }
    if (priority_ == RwPriority::Readers) {
      read_cv_.wait(lk, [this] { return !writer_active_; });
    } else {
      read_cv_.wait(
          lk, [this] { return !writer_active_ && waiting_writers_ == 0; });
    }
    --waiting_readers_;
    ++active_readers_;
    if (log_) {
      log_->record(RwEvent::Enter, 'R', id, active_readers_,
                   writer_active_ ? 1 : 0);
    }
  }
}

void ReadersWriters::read_unlock(int id) {
  std::lock_guard<std::mutex> lk(mutex_);
  --active_readers_;
  if (log_) {
    log_->record(RwEvent::Exit, 'R', id, active_readers_,
                 writer_active_ ? 1 : 0);
  }
  if (active_readers_ == 0) {
    if (waiting_writers_ > 0) {
      if (log_) log_->record(RwEvent::Wake, 'W', -1, active_readers_, 0);
      write_cv_.notify_one();
    } else if (waiting_readers_ > 0) {
      if (log_) log_->record(RwEvent::Wake, 'R', -1, active_readers_, 0);
      read_cv_.notify_all();
    }
  } else if (priority_ == RwPriority::Readers && waiting_readers_ > 0) {
    if (log_) log_->record(RwEvent::Wake, 'R', -1, active_readers_, 0);
    read_cv_.notify_all();
  }
}

void ReadersWriters::write_lock(int id) {
  {
    std::unique_lock<std::mutex> lk(mutex_);
    ++waiting_writers_;
    const bool need_wait = writer_active_ || active_readers_ > 0;
    if (need_wait && log_) {
      log_->record(RwEvent::Wait, 'W', id, active_readers_,
                   writer_active_ ? 1 : 0);
    }
    write_cv_.wait(lk,
                   [this] { return !writer_active_ && active_readers_ == 0; });
    --waiting_writers_;
    writer_active_ = true;
    if (log_) {
      log_->record(RwEvent::Enter, 'W', id, active_readers_, 1);
    }
  }
}

void ReadersWriters::write_unlock(int id) {
  std::lock_guard<std::mutex> lk(mutex_);
  writer_active_ = false;
  if (log_) {
    log_->record(RwEvent::Exit, 'W', id, active_readers_, 0);
  }
  if (priority_ == RwPriority::Writers) {
    if (waiting_writers_ > 0) {
      if (log_) log_->record(RwEvent::Wake, 'W', -1, active_readers_, 0);
      write_cv_.notify_one();
    } else if (waiting_readers_ > 0) {
      if (log_) log_->record(RwEvent::Wake, 'R', -1, active_readers_, 0);
      read_cv_.notify_all();
    }
  } else {
    if (waiting_readers_ > 0) {
      if (log_) log_->record(RwEvent::Wake, 'R', -1, active_readers_, 0);
      read_cv_.notify_all();
    } else if (waiting_writers_ > 0) {
      if (log_) log_->record(RwEvent::Wake, 'W', -1, active_readers_, 0);
      write_cv_.notify_one();
    }
  }
}

int ReadersWriters::active_readers() const {
  std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(mutex_));
  return active_readers_;
}

bool ReadersWriters::is_writer_active() const {
  std::lock_guard<std::mutex> lk(const_cast<std::mutex&>(mutex_));
  return writer_active_;
}

RwPriority ReadersWriters::priority() const { return priority_; }