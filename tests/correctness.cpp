#include "core/Board.hpp"
#include "core/Config.hpp"
#include "engines/OpenMPEngine.hpp"
#include "engines/SequentialEngine.hpp"

#include <iostream>

namespace {
void runSteps(SimulationEngine& engine, const Config& config, Board& current, int steps) {
    Board next(current.width(), current.height());
    engine.initialize(config, current);
    for (int i = 0; i < steps; ++i) {
        engine.step(current, next);
        current.data().swap(next.data());
    }
}
}

int main() {
    Config config;
    config.width = 64;
    config.height = 48;
    config.randomProbability = 0.27;
    config.seed = 42;
    config.threads = 4;

    Board initial(config.width, config.height);
    initial.randomize(config.randomProbability, config.seed);
    initial.placePattern("glider", 3, 3);
    initial.placePattern("pulsar", 20, 15);

    Board seqBoard = initial;
    Board ompBoard = initial;

    SequentialEngine seq;
    OpenMPEngine omp;
    runSteps(seq, config, seqBoard, 25);
    runSteps(omp, config, ompBoard, 25);

    if (!boardsEqual(seqBoard, ompBoard)) {
        std::cerr << "Sequential and OpenMP results differ\n";
        return 1;
    }

    std::cout << "Correctness test passed\n";
    return 0;
}

