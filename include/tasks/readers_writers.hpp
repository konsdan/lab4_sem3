#pragma once

#include <condition_variable>
#include <mutex>

#include "tasks/rw_log.hpp"

enum class RwPriority { Readers, Writers };

// блокировка типа «читатели-писатели» с настраиваемым приоритетом
// читатели могут работать одновременно, писатели - только монопольно
class ReadersWriters {
  std::mutex mutex_;
  std::condition_variable read_cv_;
  std::condition_variable write_cv_;

  int active_readers_ = 0;
  int waiting_readers_ = 0;
  int waiting_writers_ = 0;
  bool writer_active_ = false;
  const RwPriority priority_;
  RwEventLog* log_ = nullptr;

 public:
  explicit ReadersWriters(RwPriority priority, RwEventLog* log = nullptr);

  void read_lock(int id = 0);
  void read_unlock(int id = 0);
  void write_lock(int id = 0);
  void write_unlock(int id = 0);

  int active_readers() const;
  bool is_writer_active() const;
  RwPriority priority() const;
  void set_log(RwEventLog* log);
};