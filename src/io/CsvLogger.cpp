#include "io/CsvLogger.hpp"

#include <filesystem>
#include <fstream>
#include <stdexcept>

void appendBenchmarkCsv(const std::string& path, const BenchmarkResult& result) {
    const bool exists = std::filesystem::exists(path);
    if (std::filesystem::path(path).has_parent_path()) {
        std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    }
    std::ofstream out(path, std::ios::app);
    if (!out) {
        throw std::runtime_error("Cannot open CSV output: " + path);
    }
    if (!exists) {
        out << "engine,width,height,steps,threads,processes,block_size,total_time_ms,avg_step_ms,cells_per_second\n";
    }
    out << result.engine << ',' << result.width << ',' << result.height << ',' << result.steps << ','
        << result.threads << ',' << result.processes << ',' << result.blockSize << ','
        << result.totalTimeMs << ',' << result.avgStepMs << ',' << result.cellsPerSecond << '\n';
}

