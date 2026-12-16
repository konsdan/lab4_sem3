#pragma once

// адаптивная стратегия ожидания (spin-wait)
// сначала выполняет активное ожидание (spin), затем уступает управление
// (yield), а после - переходит в состояние сна (sleep)
class SpinWait {
  static constexpr int yield_threshold_ = 10;
  static constexpr int sleep_threshold_ = 20;
  int spins_ = 0;

 public:
  void wait();
  void reset();
  int spins() const;
};