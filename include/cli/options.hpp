#pragma once

#include <cstddef>

#include "tasks/readers_writers.hpp"

enum class RwPriorityChoice { Readers, Writers, Both };

// всех параметры командной строки с разумным дефолтом
struct CliOptions {
  int task = 0;  // 0 = all, 1 = race, 2 = geo, 3 = rw

  int race_threads = 4;
  int race_iterations = 5000;
  unsigned race_seed = 42;

  std::size_t geo_points = 500000;
  std::size_t geo_threads = 0;
  double geo_lon = 30.5238;
  double geo_lat = 50.4547;
  unsigned geo_seed = 123;

  RwPriorityChoice rw_priority = RwPriorityChoice::Both;
  int rw_readers = 4;
  int rw_writers = 3;
  int rw_iterations = 5;
  int rw_read_sleep_ms = 2;
  int rw_write_sleep_ms = 3;

  bool rw_log = true;          // лог событий
  int rw_log_limit = 0;        // максимум линий в логе, 0 = безлимит
  bool rw_log_wait = true;     // лог событий ожидания/запуска
  bool rw_log_summary = true;  // общая статистика после лога
};

// преобразует аргументы командной строки в параметры CLI
// выбрасывает исключение std::invalid_argument при некорректных значениях
// завершает работу при использовании --help
CliOptions parse_args(int argc, char** argv);

void print_help(const char* prog);
