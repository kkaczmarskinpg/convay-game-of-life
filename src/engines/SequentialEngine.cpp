#include "engines/SequentialEngine.hpp"

#include "core/Rules.hpp"

void SequentialEngine::initialize(const Config&, const Board&) {}

void SequentialEngine::step(Board& current, Board& next) {
    next.resize(current.width(), current.height());
    for (std::size_t y = 0; y < current.height(); ++y) {
        for (std::size_t x = 0; x < current.width(); ++x) {
            int neighbours = 0;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) continue;
                    const auto nx = static_cast<long long>(x) + dx;
                    const auto ny = static_cast<long long>(y) + dy;
                    if (nx >= 0 && ny >= 0) {
                        neighbours += current.get(static_cast<std::size_t>(nx), static_cast<std::size_t>(ny));
                    }
                }
            }
            next.set(x, y, rules::nextState(current.get(x, y), neighbours));
        }
    }
}

