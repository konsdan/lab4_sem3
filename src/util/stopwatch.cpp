#include "util/stopwatch.hpp"

void StopWatch::start() {
    start_time_ = Clock::now();
    running_ = true;
}

void StopWatch::stop() {
    stop_time_ = Clock::now();
    running_ = false;
}

void StopWatch::reset() {
    running_ = false;
    start_time_ = {};
    stop_time_ = {};
}

double StopWatch::elapsed_ms() const {
    const auto end = running_ ? Clock::now() : stop_time_;
    return std::chrono::duration<double, std::milli>(end - start_time_).count();
}

double StopWatch::elapsed_us() const {
    const auto end = running_ ? Clock::now() : stop_time_;
    return std::chrono::duration<double, std::micro>(end - start_time_).count();
}

bool StopWatch::is_running() const { return running_; }