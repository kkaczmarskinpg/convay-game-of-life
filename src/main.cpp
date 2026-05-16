#include "benchmark/Timer.hpp"
#include "core/Board.hpp"
#include "core/Config.hpp"
#include "engines/CudaEngine.hpp"
#include "engines/MPIEngine.hpp"
#include "engines/OpenMPEngine.hpp"
#include "engines/SequentialEngine.hpp"
#include "engines/SimulationEngine.hpp"
#include "io/BoardLoader.hpp"
#include "io/BoardWriter.hpp"
#include "io/CsvLogger.hpp"
#include "visual/NullRenderer.hpp"
#include "visual/SFMLRenderer.hpp"

#include <exception>
#include <chrono>
#include <iostream>
#include <memory>
#include <thread>

namespace {
std::unique_ptr<SimulationEngine> createEngine(const std::string& name) {
    if (name == "seq") return std::make_unique<SequentialEngine>();
    if (name == "openmp") return std::make_unique<OpenMPEngine>();
    if (name == "mpi") return std::make_unique<MPIEngine>();
    if (name == "cuda") return std::make_unique<CudaEngine>();
    throw std::runtime_error("Unknown engine: " + name);
}

Board makeInitialBoard(const Config& config) {
    constexpr double kDefaultRandomProbability = 0.25;

    if (!config.inputPath.empty()) {
        return loadBoardText(config.inputPath);
    }

    Board board(config.width, config.height);
    const bool noExplicitSeedState = config.randomProbability < 0.0 && config.pattern.empty();
    if (config.randomProbability >= 0.0) {
        board.randomize(config.randomProbability, config.seed);
    } else if (noExplicitSeedState) {
        board.randomize(kDefaultRandomProbability, config.seed);
    }
    if (!config.pattern.empty()) {
        const auto offsetX = config.width > 16 ? config.width / 2 - 6 : 0;
        const auto offsetY = config.height > 16 ? config.height / 2 - 6 : 0;
        if (!board.placePattern(config.pattern, offsetX, offsetY)) {
            throw std::runtime_error("Unknown pattern: " + config.pattern);
        }
    }
    return board;
}

bool rootProcess(const SimulationEngine& engine) {
    const auto* mpi = dynamic_cast<const MPIEngine*>(&engine);
    return mpi == nullptr || mpi->rank() == 0;
}

int processCount(const SimulationEngine& engine) {
    const auto* mpi = dynamic_cast<const MPIEngine*>(&engine);
    return mpi ? mpi->size() : 1;
}

void syncIfNeeded(SimulationEngine& engine, Board& board) {
    if (auto* mpi = dynamic_cast<MPIEngine*>(&engine)) {
        mpi->syncBoardToRoot(board);
    }
    if (auto* cuda = dynamic_cast<CudaEngine*>(&engine)) {
        cuda->download(board);
    }
}
}

int main(int argc, char** argv) {
    try {
        Config config = parseArgs(argc, argv);
        Board current = makeInitialBoard(config);
        Board next(current.width(), current.height());

        auto engine = createEngine(config.engine);
        engine->initialize(config, current);
        const bool isRoot = rootProcess(*engine);

        std::unique_ptr<Renderer> renderer;
        SFMLRenderer* sfml = nullptr;
        if (config.visual && isRoot) {
            auto visual = std::make_unique<SFMLRenderer>(current.width(), current.height());
            sfml = visual.get();
            renderer = std::move(visual);
        } else {
            renderer = std::make_unique<NullRenderer>();
        }

        double computeTotalMs = 0.0;
        double lastStepMs = 0.0;
        int generation = 0;

        if (sfml) {
            renderer->render(current, generation, lastStepMs);
        }

        while (generation < config.steps && renderer->isOpen()) {
            renderer->handleEvents();
            if (sfml && sfml->consumeResetRequest()) {
                current.randomize(config.randomProbability >= 0.0 ? config.randomProbability : 0.25, config.seed + generation + 1);
                engine->initialize(config, current);
            }

            const bool paused = sfml && sfml->isPaused();
            const bool shouldStep = !paused || (sfml && sfml->consumeStepRequest());
            bool stepRendered = false;
            if (shouldStep) {
                Timer stepTimer;
                engine->step(current, next);
                lastStepMs = stepTimer.elapsedMs();
                computeTotalMs += lastStepMs;
                ++generation;

                if (config.engine != "mpi" && config.engine != "cuda") {
                    current.data().swap(next.data());
                }

                if (config.saveEvery > 0 && generation % config.saveEvery == 0 && !config.outputPath.empty()) {
                    syncIfNeeded(*engine, current);
                    if (isRoot) saveBoardPGM(current, framePath(config.outputPath, generation));
                }

                if (sfml && generation % config.renderEvery == 0) {
                    syncIfNeeded(*engine, current);
                    renderer->render(current, generation, lastStepMs);
                    stepRendered = true;
                }

                if (sfml && config.delayMs > 0) {
                    std::this_thread::sleep_for(std::chrono::milliseconds(config.delayMs));
                }
            }

            if (sfml && !stepRendered && generation % config.renderEvery == 0) {
                syncIfNeeded(*engine, current);
                renderer->render(current, generation, lastStepMs);
            }

            if (sfml && sfml->consumeSaveRequest()) {
                syncIfNeeded(*engine, current);
                if (isRoot) saveBoardText(current, config.outputPath.empty() ? "board.txt" : config.outputPath);
            }
        }

        syncIfNeeded(*engine, current);
        if (isRoot && !config.outputPath.empty() && config.saveEvery == 0) {
            saveBoardText(current, config.outputPath);
        }

        if (isRoot && !config.csvPath.empty()) {
            BenchmarkResult result;
            result.engine = engine->name();
            result.width = current.width();
            result.height = current.height();
            result.steps = generation;
            result.threads = config.threads;
            result.processes = processCount(*engine);
            result.blockSize = config.engine == "cuda" ? config.cudaBlockSize : 0;
            result.totalTimeMs = computeTotalMs;
            result.avgStepMs = generation > 0 ? computeTotalMs / generation : 0.0;
            result.cellsPerSecond = computeTotalMs > 0.0
                ? (static_cast<double>(current.width()) * current.height() * generation) / (computeTotalMs / 1000.0)
                : 0.0;
            appendBenchmarkCsv(config.csvPath, result);
        }

        if (isRoot && config.benchmark) {
            std::cout << engine->name() << ": " << generation << " steps, "
                      << computeTotalMs << " ms total, "
                      << (generation > 0 ? computeTotalMs / generation : 0.0) << " ms/step\n";
        }
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }
}
