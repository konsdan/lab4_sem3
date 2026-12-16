#include <algorithm>
#include <atomic>
#include <chrono>
#include <iomanip>
#include <iostream>
#include <stdexcept>
#include <thread>
#include <vector>

#include "cli/options.hpp"
#include "tasks/geo_task.hpp"
#include "tasks/race_task.hpp"
#include "tasks/readers_writers.hpp"

namespace {

void print_race_results(const std::vector<RaceResult>& results) {
  std::cout << std::left << std::setw(24) << "primitive" << std::right
            << std::setw(12) << "expected" << std::setw(12) << "actual"
            << std::setw(14) << "buffer" << std::setw(14) << "time, ms"
            << std::setw(10) << "ok" << '\n';
  std::cout << std::string(86, '-') << '\n';
  for (const auto& r : results) {
    std::cout << std::left << std::setw(24) << r.name << std::right
              << std::setw(12) << r.expected << std::setw(12) << r.actual
              << std::setw(14) << r.buffer_size << std::setw(14) << std::fixed
              << std::setprecision(3) << r.elapsed_ms << std::setw(10)
              << (r.correct ? "yes" : "no") << '\n';
  }
}

void run_race(const CliOptions& opts) {
  std::cout << "=== task 1: race on shared buffer ===\n";
  RaceConfig cfg;
  cfg.thread_count = opts.race_threads;
  cfg.iterations = opts.race_iterations;
  cfg.seed = opts.race_seed;
  RaceTask task(cfg);
  print_race_results(task.run_all());
}

void run_geo(const CliOptions& opts) {
  std::cout << "\n=== task 2: nearest geo point ===\n";
  const auto points = generate_geo_points(opts.geo_points, opts.geo_seed);
  const GeoPoint target{opts.geo_lon, opts.geo_lat};

  std::size_t threads = opts.geo_threads;
  if (threads == 0) {
    threads = std::max(1u, std::thread::hardware_concurrency());
  }

  const auto out = run_geo_task(points, target, threads);

  std::cout << "points:       " << out.timing.point_count << '\n';
  std::cout << "threads:      " << out.timing.thread_count << '\n';
  std::cout << "target:       lon=" << target.longitude
            << " lat=" << target.latitude << '\n';
  std::cout << "single:       " << std::fixed << std::setprecision(3)
            << out.timing.single_ms << " ms\n";
  std::cout << "multi:        " << std::fixed << std::setprecision(3)
            << out.timing.multi_ms << " ms\n";
  if (out.timing.multi_ms > 0.0) {
    std::cout << "speedup:      " << std::setprecision(2)
              << out.timing.single_ms / out.timing.multi_ms << "x\n";
  }
  std::cout << "nearest:      lon=" << out.multi_result.nearest.longitude
            << " lat=" << out.multi_result.nearest.latitude
            << " dist_km=" << out.multi_result.distance_km << '\n';
  std::cout << "matches seq:  "
            << (out.single_result.index == out.multi_result.index ? "yes"
                                                                  : "no")
            << '\n';
}

const char* event_name(RwEvent ev) {
  switch (ev) {
    case RwEvent::Enter:
      return "enter";
    case RwEvent::Exit:
      return "exit ";
    case RwEvent::Wait:
      return "wait ";
    case RwEvent::Wake:
      return "wake ";
  }
  return "?????";
}

void print_rw_log(const std::vector<RwLogRecord>& records, int dropped) {
  std::cout << std::left << std::setw(10) << "time,ms" << std::setw(8)
            << "event" << std::setw(8) << "thread" << std::setw(8) << "activeR"
            << std::setw(8) << "activeW" << '\n';
  std::cout << std::string(42, '-') << '\n';

  for (const auto& r : records) {
    std::string thread = (r.kind == 'R' ? "R" : "W");
    if (r.id >= 0)
      thread += std::to_string(r.id);
    else
      thread += "-";
    std::cout << std::left << std::setw(10) << std::fixed
              << std::setprecision(1) << r.time_ms << std::setw(8)
              << event_name(r.event) << std::setw(8) << thread << std::setw(8)
              << r.active_readers << std::setw(8) << r.active_writers << '\n';
  }
  if (dropped > 0) {
    std::cout << "... (" << dropped << " events dropped by --rw-log-limit)\n";
  }
}

void run_rw(const CliOptions& opts, RwPriority priority) {
  RwEventLog log;
  log.configure(opts.rw_log_limit, opts.rw_log_wait);
  log.start();

  ReadersWriters rw(priority, opts.rw_log ? &log : nullptr);

  std::atomic<int> shared_value{0};
  std::atomic<int> concurrent_readers{0};
  std::atomic<int> max_concurrent_readers{0};
  std::atomic<int> concurrent_writers{0};
  std::atomic<int> max_concurrent_writers{0};

  const int rw_readers = opts.rw_readers;
  const int rw_writers = opts.rw_writers;
  const int iterations = opts.rw_iterations;
  const auto read_sleep = std::chrono::milliseconds(opts.rw_read_sleep_ms);
  const auto write_sleep = std::chrono::milliseconds(opts.rw_write_sleep_ms);

  auto reader = [&](int id) {
    for (int i = 0; i < iterations; ++i) {
      rw.read_lock(id);
      const int now = ++concurrent_readers;
      int prev = max_concurrent_readers.load();
      while (now > prev &&
             !max_concurrent_readers.compare_exchange_weak(prev, now)) {
      }
      (void)shared_value.load();
      std::this_thread::sleep_for(read_sleep);
      --concurrent_readers;
      rw.read_unlock(id);
    }
  };

  auto writer = [&](int id) {
    for (int i = 0; i < iterations; ++i) {
      rw.write_lock(id);
      const int now = ++concurrent_writers;
      int prev = max_concurrent_writers.load();
      while (now > prev &&
             !max_concurrent_writers.compare_exchange_weak(prev, now)) {
      }
      shared_value.store(shared_value.load() + 1);
      std::this_thread::sleep_for(write_sleep);
      --concurrent_writers;
      rw.write_unlock(id);
    }
  };

  std::vector<std::thread> workers;
  for (int i = 0; i < rw_readers; ++i) workers.emplace_back(reader, i);
  for (int i = 0; i < rw_writers; ++i) workers.emplace_back(writer, i);
  for (auto& w : workers) w.join();

  std::cout << "priority:     "
            << (priority == RwPriority::Readers ? "readers" : "writers")
            << '\n';
  std::cout << "readers:      " << rw_readers << "  writers: " << rw_writers
            << "  iterations: " << iterations << '\n';
  std::cout << "read sleep:   " << opts.rw_read_sleep_ms
            << " ms  write sleep: " << opts.rw_write_sleep_ms << " ms\n";

  if (opts.rw_log) {
    const auto records = log.snapshot();
    print_rw_log(records, log.dropped());
  }

  if (opts.rw_log_summary) {
    std::cout << "\nsummary:\n";
    std::cout << "  final value: " << shared_value.load() << " (expected "
              << rw_writers * iterations << ")\n";
    std::cout << "  max readers: " << max_concurrent_readers.load() << '\n';
    std::cout << "  max writers: " << max_concurrent_writers.load() << '\n';
  }
}

}  // namespace

int main(int argc, char** argv) {
  CliOptions opts;
  try {
    opts = parse_args(argc, argv);
  } catch (const std::exception& e) {
    std::cerr << "error: " << e.what() << '\n';
    std::cerr << "use --help for usage\n";
    return 2;
  }

  if (opts.task == 0 || opts.task == 1) {
    run_race(opts);
  }

  if (opts.task == 0 || opts.task == 2) {
    run_geo(opts);
  }

  if (opts.task == 0 || opts.task == 3) {
    std::cout << "\n=== task 3: readers-writers ===\n";
    const bool run_readers = opts.rw_priority == RwPriorityChoice::Both ||
                             opts.rw_priority == RwPriorityChoice::Readers;
    const bool run_writers = opts.rw_priority == RwPriorityChoice::Both ||
                             opts.rw_priority == RwPriorityChoice::Writers;

    if (run_readers) run_rw(opts, RwPriority::Readers);
    if (run_readers && run_writers) std::cout << '\n';
    if (run_writers) run_rw(opts, RwPriority::Writers);
  }

  return 0;
}
