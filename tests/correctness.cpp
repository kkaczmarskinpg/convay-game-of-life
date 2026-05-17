#include "core/Board.hpp"
#include "core/Config.hpp"
#include "engines/CudaEngine.hpp"
#include "engines/MPIEngine.hpp"
#include "engines/OpenMPEngine.hpp"
#include "engines/SequentialEngine.hpp"

#include <iostream>

namespace {
bool usesInternalBuffers(const SimulationEngine& engine) {
    return dynamic_cast<const MPIEngine*>(&engine) != nullptr ||
           dynamic_cast<const CudaEngine*>(&engine) != nullptr;
}

void syncBoardIfNeeded(SimulationEngine& engine, Board& board) {
    if (auto* mpi = dynamic_cast<MPIEngine*>(&engine)) {
        mpi->syncBoardToRoot(board);
    }
    if (auto* cuda = dynamic_cast<CudaEngine*>(&engine)) {
        cuda->download(board);
    }
}

void runSteps(SimulationEngine& engine, const Config& config, Board& current, int steps) {
    Board next(current.width(), current.height());
    engine.initialize(config, current);
    for (int i = 0; i < steps; ++i) {
        engine.step(current, next);
        if (!usesInternalBuffers(engine)) {
            current.data().swap(next.data());
        }
    }
    syncBoardIfNeeded(engine, current);
}

bool compareOrReport(const char* label, const Board& expected, const Board& actual) {
    if (!boardsEqual(expected, actual)) {
        std::cerr << label << " results differ\n";
        return false;
    }
    return true;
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

    if (!compareOrReport("Sequential and OpenMP", seqBoard, ompBoard)) return 1;

#ifdef HAVE_MPI
    Board mpiBoard = initial;
    MPIEngine mpi;
    runSteps(mpi, config, mpiBoard, 25);
    if (!compareOrReport("Sequential and MPI", seqBoard, mpiBoard)) return 1;
#else
    std::cout << "MPI not built; skipping MPI correctness\n";
#endif

#ifdef HAVE_CUDA
    try {
        Board cudaBoard = initial;
        CudaEngine cuda;
        runSteps(cuda, config, cudaBoard, 25);
        if (!compareOrReport("Sequential and CUDA", seqBoard, cudaBoard)) return 1;
    } catch (const std::exception& ex) {
        std::cout << "CUDA test skipped: " << ex.what() << '\n';
    }
#else
    std::cout << "CUDA not built; skipping CUDA correctness\n";
#endif

    std::cout << "Correctness test passed\n";
    return 0;
}

