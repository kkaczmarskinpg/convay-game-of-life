#include "benchmark/Timer.hpp"

void Timer::reset() {
    start_ = std::chrono::steady_clock::now();
}

double Timer::elapsedMs() const {
    const auto elapsed = std::chrono::steady_clock::now() - start_;
    return std::chrono::duration<double, std::milli>(elapsed).count();
}

