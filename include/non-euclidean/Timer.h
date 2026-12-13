#pragma once
#include <chrono>
#include <cstdint>

class Timer {
public:
  Timer() = default;

  void Start() {
    t1 = Clock::now();
  }

  float Stop() {
    t2 = Clock::now();
    return SecondsBetween(t1, t2);
  }

  int64_t GetTicks() {
    t2 = Clock::now();
    return TicksFrom(t2);
  }

  int64_t SecondsToTicks(float s) {
    return static_cast<int64_t>(static_cast<double>(s) * static_cast<double>(kTicksPerSecond));
  }

  float StopStart() {
    const float result = Stop();
    t1 = t2;
    return result;
  }

private:
  using Clock = std::chrono::steady_clock;
  using TimePoint = Clock::time_point;

  static constexpr int64_t kTicksPerSecond = 1000000000LL; // nanoseconds

  static int64_t TicksFrom(TimePoint tp) {
    return std::chrono::duration_cast<std::chrono::nanoseconds>(
      tp.time_since_epoch()).count();
  }

  static float SecondsBetween(TimePoint a, TimePoint b) {
    return std::chrono::duration<float>(b - a).count();
  }

  TimePoint t1{};
  TimePoint t2{};
};
