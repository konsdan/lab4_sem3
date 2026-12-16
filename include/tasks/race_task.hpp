#pragma once

#include <string>
#include <vector>

enum class SyncPrimitive {
  None,
  Mutex,
  Semaphore,
  Barrier,
  SpinLock,
  SpinWait,
  Monitor
};

struct RaceResult {
  std::string name;
  long long expected = 0;
  long long actual = 0;
  std::size_t buffer_size = 0;
  double elapsed_ms = 0.0;
  bool correct = false;
};

struct RaceConfig {
  int thread_count = 4;
  int iterations = 5000;
  unsigned seed = 42;
};

// выполняет все примитивы и возвращает их результаты
class RaceTask {
  RaceConfig config_;

  RaceResult run_unsafe();
  RaceResult run_mutex();
  RaceResult run_semaphore();
  RaceResult run_barrier();
  RaceResult run_spin_lock();
  RaceResult run_spin_wait();
  RaceResult run_monitor();

 public:
  explicit RaceTask(RaceConfig config);

  std::vector<RaceResult> run_all();
  RaceResult run(SyncPrimitive primitive);
};