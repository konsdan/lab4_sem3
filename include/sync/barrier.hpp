#pragma once

#include <condition_variable>
#include <mutex>

// многоразовый барьер для потоков
// блокирует прибывающие потоки до тех пор, пока не прибудут все ожидаемые
// потоки
class Barrier {
  std::mutex mutex_;
  std::condition_variable cv_;
  const int expected_;
  int arrived_ = 0;
  int generation_ = 0;

 public:
  explicit Barrier(int count);
  void arrive_and_wait();
  int expected() const;
};