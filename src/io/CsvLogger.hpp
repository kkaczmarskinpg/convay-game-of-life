#pragma once

#include "core/Config.hpp"

#include <string>

struct BenchmarkResult {
    std::string engine;
    std::size_t width = 0;
    std::size_t height = 0;
    int steps = 0;
    int threads = 0;
    int processes = 1;
    int blockSize = 0;
    double totalTimeMs = 0.0;
    double avgStepMs = 0.0;
    double cellsPerSecond = 0.0;
};

void appendBenchmarkCsv(const std::string& path, const BenchmarkResult& result);

