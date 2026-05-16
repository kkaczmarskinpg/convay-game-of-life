#pragma once

#include <chrono>

class Timer {
public:
    void reset();
    double elapsedMs() const;

private:
    std::chrono::steady_clock::time_point start_{std::chrono::steady_clock::now()};
};

