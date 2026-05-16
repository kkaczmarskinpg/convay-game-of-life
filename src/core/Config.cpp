#include "core/Config.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
std::string requireValue(int& i, int argc, char** argv, const std::string& flag) {
    if (i + 1 >= argc) {
        throw std::runtime_error("Missing value for " + flag);
    }
    return argv[++i];
}
}

Config parseArgs(int argc, char** argv) {
    Config config;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--engine") config.engine = requireValue(i, argc, argv, arg);
        else if (arg == "--width") config.width = std::stoull(requireValue(i, argc, argv, arg));
        else if (arg == "--height") config.height = std::stoull(requireValue(i, argc, argv, arg));
        else if (arg == "--steps") config.steps = std::stoi(requireValue(i, argc, argv, arg));
        else if (arg == "--threads") config.threads = std::stoi(requireValue(i, argc, argv, arg));
        else if (arg == "--random") config.randomProbability = std::stod(requireValue(i, argc, argv, arg));
        else if (arg == "--seed") config.seed = std::stoull(requireValue(i, argc, argv, arg));
        else if (arg == "--pattern") config.pattern = requireValue(i, argc, argv, arg);
        else if (arg == "--input") config.inputPath = requireValue(i, argc, argv, arg);
        else if (arg == "--output") config.outputPath = requireValue(i, argc, argv, arg);
        else if (arg == "--save-every") config.saveEvery = std::stoi(requireValue(i, argc, argv, arg));
        else if (arg == "--render-every") config.renderEvery = std::stoi(requireValue(i, argc, argv, arg));
        else if (arg == "--delay-ms") config.delayMs = std::stoi(requireValue(i, argc, argv, arg));
        else if (arg == "--csv") config.csvPath = requireValue(i, argc, argv, arg);
        else if (arg == "--headless") { config.headless = true; config.visual = false; }
        else if (arg == "--visual" || arg == "--gui") { config.visual = true; config.headless = false; }
        else if (arg == "--benchmark") config.benchmark = true;
        else if (arg == "--cuda-block") config.cudaBlockSize = std::stoi(requireValue(i, argc, argv, arg));
        else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            std::exit(0);
        } else {
            throw std::runtime_error("Unknown argument: " + arg);
        }
    }
    if (config.renderEvery <= 0) config.renderEvery = 1;
    if (config.delayMs < 0) config.delayMs = 0;
    if (config.steps < 0) config.steps = 0;
    return config;
}

void printUsage(const char* executable) {
    std::cout
        << "Usage: " << executable << " [options]\n"
        << "  --engine seq|openmp|mpi|cuda\n"
        << "  --width N --height N --steps N --threads N\n"
        << "  --random P --seed N --pattern glider|blinker|toad|beacon|pulsar\n"
        << "  --input path --output path --save-every N --render-every N --delay-ms N\n"
        << "  --headless | --visual | --gui --csv path --benchmark\n";
}
