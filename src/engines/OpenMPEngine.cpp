#include "engines/OpenMPEngine.hpp"

#include "core/Rules.hpp"

#ifdef HAVE_OPENMP
#include <omp.h>
#endif

void OpenMPEngine::initialize(const Config& config, const Board&) {
    threads_ = config.threads;
#ifdef HAVE_OPENMP
    if (threads_ > 0) {
        omp_set_num_threads(threads_);
    }
#endif
}

void OpenMPEngine::step(Board& current, Board& next) {
    next.resize(current.width(), current.height());
    const auto width = current.width();
    const auto height = current.height();

    // OpenMP backend: independent cell updates into the second buffer.
#ifdef HAVE_OPENMP
#pragma omp parallel for collapse(2) schedule(static)
#endif
    for (long long y = 0; y < static_cast<long long>(height); ++y) {
        for (long long x = 0; x < static_cast<long long>(width); ++x) {
            int neighbours = 0;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) continue;
                    const auto nx = x + dx;
                    const auto ny = y + dy;
                    if (nx >= 0 && ny >= 0) {
                        neighbours += current.get(static_cast<std::size_t>(nx), static_cast<std::size_t>(ny));
                    }
                }
            }
            next.raw()[static_cast<std::size_t>(y) * width + static_cast<std::size_t>(x)] =
                rules::nextState(current.get(static_cast<std::size_t>(x), static_cast<std::size_t>(y)), neighbours);
        }
    }
}

