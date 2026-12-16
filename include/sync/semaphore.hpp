#pragma once

#include <condition_variable>
#include <mutex>

// семафор-счётчик
// операция захвата (acquire) блокирует выполнение, пока значение счётчика равно
// нулю; операция освобождения (release) увеличивает значение счётчика
class Semaphore {
  std::mutex mutex_;
  std::condition_variable cv_;
  int count_ = 0;

 public:
  explicit Semaphore(int initial);
  void acquire();
  void release();
  int count() const;
};