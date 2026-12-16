#include "tasks/race_task.hpp"

#include <atomic>
#include <mutex>
#include <random>
#include <thread>
#include <vector>

#include "sync/barrier.hpp"
#include "sync/monitor.hpp"
#include "sync/semaphore.hpp"
#include "sync/spin_lock.hpp"
#include "sync/spin_wait.hpp"
#include "util/stopwatch.hpp"

namespace {

// возвращает случайный печатный ASCII-символ
char random_ascii(std::mt19937& rng) {
  std::uniform_int_distribution<int> dist(33, 126);
  return static_cast<char>(dist(rng));
}

// выполняет рабочую нагрузку с использованием предоставленного пользователем
// синхронного исполнителя (sync runner) sync_runner принимает вызываемый объект
// (callable) и выполняет его в рамках своего примитива
template <typename SyncRunner>
RaceResult run_with_sync(int threads, int iters, unsigned seed,
                         const std::string& name, SyncRunner sync_runner) {
  std::string buffer;
  long long counter = 0;

  std::vector<std::thread> workers;
  workers.reserve(static_cast<std::size_t>(threads));

  StopWatch sw;
  sw.start();

  for (int t = 0; t < threads; ++t) {
    workers.emplace_back([&, t] {
      std::mt19937 rng(seed + static_cast<unsigned>(t) * 9973u);
      for (int i = 0; i < iters; ++i) {
        const char c = random_ascii(rng);
        sync_runner([&] {
          buffer.push_back(c);
          ++counter;
        });
      }
    });
  }
  for (auto& w : workers) w.join();
  sw.stop();

  RaceResult r;
  r.name = name;
  r.expected = static_cast<long long>(threads) * iters;
  r.actual = counter;
  r.buffer_size = buffer.size();
  r.elapsed_ms = sw.elapsed_ms();
  r.correct = (r.actual == r.expected) &&
              (r.buffer_size == static_cast<std::size_t>(r.expected));
  return r;
}

}  // namespace

RaceTask::RaceTask(RaceConfig config) : config_(config) {}

RaceResult RaceTask::run_unsafe() {
  const int threads = config_.thread_count;
  const int iters = config_.iterations;
  const std::size_t total =
      static_cast<std::size_t>(threads) * static_cast<std::size_t>(iters);

  std::vector<char> buffer(total, '\0');
  std::atomic<std::size_t> idx{0};
  long long racy_counter = 0;

  std::vector<std::thread> workers;
  workers.reserve(static_cast<std::size_t>(threads));

  StopWatch sw;
  sw.start();
  for (int t = 0; t < threads; ++t) {
    workers.emplace_back([&, t] {
      std::mt19937 rng(config_.seed + static_cast<unsigned>(t) * 9973u);
      for (int i = 0; i < iters; ++i) {
        const char c = random_ascii(rng);
        const std::size_t pos = idx.fetch_add(1, std::memory_order_relaxed);
        if (pos < total) buffer[pos] = c;
        ++racy_counter;  // намеренная гонка данных
      }
    });
  }
  for (auto& w : workers) w.join();
  sw.stop();

  RaceResult r;
  r.name = "None (data race)";
  r.expected = static_cast<long long>(total);
  r.actual = racy_counter;
  r.buffer_size = total;
  r.elapsed_ms = sw.elapsed_ms();
  r.correct = (r.actual == r.expected);
  return r;
}

RaceResult RaceTask::run_mutex() {
  std::mutex m;
  return run_with_sync(config_.thread_count, config_.iterations, config_.seed,
                       "Mutex", [&](auto&& fn) {
                         std::lock_guard<std::mutex> lk(m);
                         fn();
                       });
}

RaceResult RaceTask::run_semaphore() {
  Semaphore sem(1);
  return run_with_sync(config_.thread_count, config_.iterations, config_.seed,
                       "Semaphore", [&](auto&& fn) {
                         sem.acquire();
                         fn();
                         sem.release();
                       });
}

RaceResult RaceTask::run_barrier() {
  Barrier barrier(config_.thread_count);
  std::mutex m;
  return run_with_sync(config_.thread_count, config_.iterations, config_.seed,
                       "Barrier", [&](auto&& fn) {
                         barrier.arrive_and_wait();
                         std::lock_guard<std::mutex> lk(m);
                         fn();
                       });
}

RaceResult RaceTask::run_spin_lock() {
  SpinLock lock;
  return run_with_sync(config_.thread_count, config_.iterations, config_.seed,
                       "SpinLock", [&](auto&& fn) {
                         lock.lock();
                         fn();
                         lock.unlock();
                       });
}

RaceResult RaceTask::run_spin_wait() {
  SpinLock lock;
  return run_with_sync(config_.thread_count, config_.iterations, config_.seed,
                       "SpinWait + SpinLock", [&](auto&& fn) {
                         SpinWait wait;
                         while (!lock.try_lock()) {
                           wait.wait();
                         }
                         fn();
                         lock.unlock();
                       });
}

RaceResult RaceTask::run_monitor() {
  Monitor m;
  return run_with_sync(config_.thread_count, config_.iterations, config_.seed,
                       "Monitor", [&](auto&& fn) {
                         auto lk = m.make_lock();
                         fn();
                       });
}

std::vector<RaceResult> RaceTask::run_all() {
  std::vector<RaceResult> out;
  out.reserve(7);
  out.push_back(run_unsafe());
  out.push_back(run_mutex());
  out.push_back(run_semaphore());
  out.push_back(run_barrier());
  out.push_back(run_spin_lock());
  out.push_back(run_spin_wait());
  out.push_back(run_monitor());
  return out;
}

RaceResult RaceTask::run(SyncPrimitive primitive) {
  switch (primitive) {
    case SyncPrimitive::None:
      return run_unsafe();
    case SyncPrimitive::Mutex:
      return run_mutex();
    case SyncPrimitive::Semaphore:
      return run_semaphore();
    case SyncPrimitive::Barrier:
      return run_barrier();
    case SyncPrimitive::SpinLock:
      return run_spin_lock();
    case SyncPrimitive::SpinWait:
      return run_spin_wait();
    case SyncPrimitive::Monitor:
      return run_monitor();
  }
  return run_unsafe();
}