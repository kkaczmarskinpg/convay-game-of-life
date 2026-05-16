#pragma once

#include <cstdint>
#include <string>

struct Config {
    std::string engine = "seq";
    std::size_t width = 80;
    std::size_t height = 60;
    int steps = 100;
    int threads = 0;
    double randomProbability = -1.0;
    uint64_t seed = 1;
    std::string pattern;
    std::string inputPath;
    std::string outputPath;
    int saveEvery = 0;
    int renderEvery = 1;
    int delayMs = 0;
    bool headless = true;
    bool visual = false;
    std::string csvPath;
    bool benchmark = false;
    int cudaBlockSize = 16;
};

Config parseArgs(int argc, char** argv);
void printUsage(const char* executable);
