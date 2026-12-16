#include "cli/options.hpp"

#include <getopt.h>

#include <cctype>
#include <cerrno>
#include <climits>
#include <cstdlib>
#include <cstring>
#include <iostream>
#include <limits>
#include <stdexcept>
#include <string>

namespace {

[[noreturn]] void fail(const std::string& msg) {
  throw std::invalid_argument(msg);
}

int parse_int(const char* s, const char* name) {
  char* end = nullptr;
  errno = 0;
  long v = std::strtol(s, &end, 10);
  if (errno != 0 || end == s || *end != '\0') {
    fail(std::string(name) + ": not an integer");
  }
  if (v < INT_MIN || v > INT_MAX) {
    fail(std::string(name) + ": out of int range");
  }
  return static_cast<int>(v);
}

unsigned parse_unsigned(const char* s, const char* name) {
  if (s[0] == '-' && std::isdigit(static_cast<unsigned char>(s[1]))) {
    fail(std::string(name) + ": must be non-negative");
  }
  char* end = nullptr;
  errno = 0;
  unsigned long v = std::strtoul(s, &end, 10);
  if (errno != 0 || end == s || *end != '\0') {
    fail(std::string(name) + ": not an unsigned integer");
  }
  if (v > std::numeric_limits<unsigned>::max()) {
    fail(std::string(name) + ": out of unsigned range");
  }
  return static_cast<unsigned>(v);
}

double parse_double(const char* s, const char* name) {
  char* end = nullptr;
  errno = 0;
  double v = std::strtod(s, &end);
  if (errno != 0 || end == s || *end != '\0') {
    fail(std::string(name) + ": not a number");
  }
  return v;
}

bool parse_bool(const char* s, const char* name) {
  if (std::strcmp(s, "1") == 0 || std::strcmp(s, "true") == 0) return true;
  if (std::strcmp(s, "0") == 0 || std::strcmp(s, "false") == 0) return false;
  fail(std::string(name) + ": expected 0/1 or true/false");
}

RwPriorityChoice parse_priority(const char* s) {
  if (std::strcmp(s, "readers") == 0) return RwPriorityChoice::Readers;
  if (std::strcmp(s, "writers") == 0) return RwPriorityChoice::Writers;
  if (std::strcmp(s, "both") == 0) return RwPriorityChoice::Both;
  fail("--rw-priority: expected 'readers', 'writers' or 'both'");
}

enum LongOpt {
  OptRaceThreads = 1000,
  OptRaceIterations,
  OptRaceSeed,
  OptGeoPoints,
  OptGeoThreads,
  OptGeoLon,
  OptGeoLat,
  OptGeoSeed,
  OptRwPriority,
  OptRwReaders,
  OptRwWriters,
  OptRwIterations,
  OptRwReadSleep,
  OptRwWriteSleep,
  OptRwLog,
  OptRwLogLimit,
  OptRwLogWait,
  OptRwLogSummary,
};

}  // namespace

void print_help(const char* prog) {
  std::cout
      << "usage: " << prog << " [options]\n\n"
      << "general:\n"
      << "  -t, --task N             0=all (default), 1=race, 2=geo, 3=rw\n"
      << "  -h, --help               show this help\n\n"
      << "task 1 (race):\n"
      << "  --race-threads N         worker threads (default 4)\n"
      << "  --race-iterations N      iterations per thread (default 5000)\n"
      << "  --race-seed N            rng seed (default 42)\n\n"
      << "task 2 (nearest geo point):\n"
      << "  --geo-points N           number of random points (default 500000)\n"
      << "  --geo-threads N          worker threads, 0=hw concurrency (default "
         "0)\n"
      << "  --geo-lon X              target longitude in degrees (default "
         "30.5238)\n"
      << "  --geo-lat X              target latitude in degrees (default "
         "50.4547)\n"
      << "  --geo-seed N             rng seed (default 123)\n\n"
      << "task 3 (readers-writers):\n"
      << "  --rw-priority P          'readers', 'writers' or 'both' (default "
         "both)\n"
      << "  --rw-readers N           reader thread count (default 4)\n"
      << "  --rw-writers N           writer thread count (default 3)\n"
      << "  --rw-iterations N        iterations per thread (default 5)\n"
      << "  --rw-read-sleep MS       reader sleep per iteration in ms (default "
         "2)\n"
      << "  --rw-write-sleep MS      writer sleep per iteration in ms (default "
         "3)\n"
      << "  --rw-log BOOL            print event log 0/1 (default 1)\n"
      << "  --rw-log-limit N         max log lines, 0 = unlimited (default "
         "0)\n"
      << "  --rw-log-wait BOOL       log wait/wake events (default 1)\n"
      << "  --rw-log-summary BOOL    print summary after log (default 1)\n\n"
      << "note: negative numeric arguments should use --opt=-1.5 form\n";
}

CliOptions parse_args(int argc, char** argv) {
  CliOptions o;

  static struct option long_opts[] = {
      {"task", required_argument, nullptr, 't'},
      {"help", no_argument, nullptr, 'h'},
      {"race-threads", required_argument, nullptr, OptRaceThreads},
      {"race-iterations", required_argument, nullptr, OptRaceIterations},
      {"race-seed", required_argument, nullptr, OptRaceSeed},
      {"geo-points", required_argument, nullptr, OptGeoPoints},
      {"geo-threads", required_argument, nullptr, OptGeoThreads},
      {"geo-lon", required_argument, nullptr, OptGeoLon},
      {"geo-lat", required_argument, nullptr, OptGeoLat},
      {"geo-seed", required_argument, nullptr, OptGeoSeed},
      {"rw-priority", required_argument, nullptr, OptRwPriority},
      {"rw-readers", required_argument, nullptr, OptRwReaders},
      {"rw-writers", required_argument, nullptr, OptRwWriters},
      {"rw-iterations", required_argument, nullptr, OptRwIterations},
      {"rw-read-sleep", required_argument, nullptr, OptRwReadSleep},
      {"rw-write-sleep", required_argument, nullptr, OptRwWriteSleep},
      {"rw-log", required_argument, nullptr, OptRwLog},
      {"rw-log-limit", required_argument, nullptr, OptRwLogLimit},
      {"rw-log-wait", required_argument, nullptr, OptRwLogWait},
      {"rw-log-summary", required_argument, nullptr, OptRwLogSummary},
      {nullptr, 0, nullptr, 0}};

  opterr = 0;
  optind = 0;

  int opt;
  int idx = 0;
  while ((opt = getopt_long(argc, argv, "t:h", long_opts, &idx)) != -1) {
    switch (opt) {
      case 't':
        o.task = parse_int(optarg, "--task");
        if (o.task < 0 || o.task > 3) fail("--task: must be 0..3");
        break;
      case 'h':
        print_help(argv[0]);
        std::exit(0);
      case OptRaceThreads:
        o.race_threads = parse_int(optarg, "--race-threads");
        break;
      case OptRaceIterations:
        o.race_iterations = parse_int(optarg, "--race-iterations");
        break;
      case OptRaceSeed:
        o.race_seed = parse_unsigned(optarg, "--race-seed");
        break;
      case OptGeoPoints: {
        int v = parse_int(optarg, "--geo-points");
        if (v <= 0) fail("--geo-points: must be > 0");
        o.geo_points = static_cast<std::size_t>(v);
        break;
      }
      case OptGeoThreads: {
        int v = parse_int(optarg, "--geo-threads");
        if (v < 0) fail("--geo-threads: must be >= 0");
        o.geo_threads = static_cast<std::size_t>(v);
        break;
      }
      case OptGeoLon:
        o.geo_lon = parse_double(optarg, "--geo-lon");
        break;
      case OptGeoLat:
        o.geo_lat = parse_double(optarg, "--geo-lat");
        break;
      case OptGeoSeed:
        o.geo_seed = parse_unsigned(optarg, "--geo-seed");
        break;
      case OptRwPriority:
        o.rw_priority = parse_priority(optarg);
        break;
      case OptRwReaders:
        o.rw_readers = parse_int(optarg, "--rw-readers");
        break;
      case OptRwWriters:
        o.rw_writers = parse_int(optarg, "--rw-writers");
        break;
      case OptRwIterations:
        o.rw_iterations = parse_int(optarg, "--rw-iterations");
        break;
      case OptRwReadSleep:
        o.rw_read_sleep_ms = parse_int(optarg, "--rw-read-sleep");
        break;
      case OptRwWriteSleep:
        o.rw_write_sleep_ms = parse_int(optarg, "--rw-write-sleep");
        break;
      case OptRwLog:
        o.rw_log = parse_bool(optarg, "--rw-log");
        break;
      case OptRwLogLimit: {
        int v = parse_int(optarg, "--rw-log-limit");
        if (v < 0) fail("--rw-log-limit: must be >= 0");
        o.rw_log_limit = v;
        break;
      }
      case OptRwLogWait:
        o.rw_log_wait = parse_bool(optarg, "--rw-log-wait");
        break;
      case OptRwLogSummary:
        o.rw_log_summary = parse_bool(optarg, "--rw-log-summary");
        break;
      case '?':
      default:
        fail("invalid option or missing argument, use --help");
    }
  }

  if (optind < argc) {
    fail(std::string("unexpected argument: ") + argv[optind]);
  }

  if (o.race_threads <= 0) fail("--race-threads: must be > 0");
  if (o.race_iterations <= 0) fail("--race-iterations: must be > 0");
  if (o.geo_lon < -180.0 || o.geo_lon > 180.0)
    fail("--geo-lon: must be in [-180, 180]");
  if (o.geo_lat < -90.0 || o.geo_lat > 90.0)
    fail("--geo-lat: must be in [-90, 90]");
  if (o.rw_readers < 0) fail("--rw-readers: must be >= 0");
  if (o.rw_writers < 0) fail("--rw-writers: must be >= 0");
  if (o.rw_readers == 0 && o.rw_writers == 0) {
    fail("--rw-readers/--rw-writers: at least one must be > 0");
  }
  if (o.rw_iterations <= 0) fail("--rw-iterations: must be > 0");
  if (o.rw_read_sleep_ms < 0) fail("--rw-read-sleep: must be >= 0");
  if (o.rw_write_sleep_ms < 0) fail("--rw-write-sleep: must be >= 0");

  return o;
}
