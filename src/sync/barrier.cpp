#include "sync/barrier.hpp"

Barrier::Barrier(int count) : expected_(count) {}

void Barrier::arrive_and_wait() {
    std::unique_lock<std::mutex> lk(mutex_);
    const int gen = generation_;
    if (++arrived_ == expected_) {
        arrived_ = 0;
        ++generation_;
        cv_.notify_all();
    } else {
        cv_.wait(lk, [this, gen] { return gen != generation_; });
    }
}

int Barrier::expected() const { return expected_; }