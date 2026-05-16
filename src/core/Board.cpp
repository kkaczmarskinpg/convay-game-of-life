#include "core/Board.hpp"

#include <algorithm>
#include <random>
#include <stdexcept>
#include <unordered_map>
#include <utility>

namespace {
using Pattern = std::vector<std::pair<std::size_t, std::size_t>>;

const std::unordered_map<std::string, Pattern>& patterns() {
    static const std::unordered_map<std::string, Pattern> kPatterns{
        {"glider", {{1, 0}, {2, 1}, {0, 2}, {1, 2}, {2, 2}}},
        {"blinker", {{0, 1}, {1, 1}, {2, 1}}},
        {"toad", {{1, 0}, {2, 0}, {3, 0}, {0, 1}, {1, 1}, {2, 1}}},
        {"beacon", {{0, 0}, {1, 0}, {0, 1}, {3, 2}, {2, 3}, {3, 3}}},
        {"pulsar",
         {{2, 0}, {3, 0}, {4, 0}, {8, 0}, {9, 0}, {10, 0},
          {0, 2}, {5, 2}, {7, 2}, {12, 2}, {0, 3}, {5, 3}, {7, 3}, {12, 3},
          {0, 4}, {5, 4}, {7, 4}, {12, 4}, {2, 5}, {3, 5}, {4, 5},
          {8, 5}, {9, 5}, {10, 5}, {2, 7}, {3, 7}, {4, 7}, {8, 7},
          {9, 7}, {10, 7}, {0, 8}, {5, 8}, {7, 8}, {12, 8}, {0, 9},
          {5, 9}, {7, 9}, {12, 9}, {0, 10}, {5, 10}, {7, 10}, {12, 10},
          {2, 12}, {3, 12}, {4, 12}, {8, 12}, {9, 12}, {10, 12}}}};
    return kPatterns;
}
}

Board::Board(std::size_t width, std::size_t height) {
    resize(width, height);
}

void Board::resize(std::size_t width, std::size_t height) {
    width_ = width;
    height_ = height;
    cells_.assign(width_ * height_, 0);
}

uint8_t Board::get(std::size_t x, std::size_t y) const {
    if (x >= width_ || y >= height_) {
        return 0;
    }
    return cells_[index(x, y)];
}

void Board::set(std::size_t x, std::size_t y, uint8_t value) {
    if (x >= width_ || y >= height_) {
        throw std::out_of_range("Board::set out of range");
    }
    cells_[index(x, y)] = value ? 1 : 0;
}

void Board::randomize(double probability, uint64_t seed) {
    probability = std::clamp(probability, 0.0, 1.0);
    std::mt19937_64 rng(seed);
    std::bernoulli_distribution alive(probability);
    for (auto& cell : cells_) {
        cell = alive(rng) ? 1 : 0;
    }
}

void Board::clear() {
    std::fill(cells_.begin(), cells_.end(), 0);
}

bool Board::placePattern(const std::string& patternName, std::size_t offsetX, std::size_t offsetY) {
    const auto it = patterns().find(patternName);
    if (it == patterns().end()) {
        return false;
    }
    for (const auto& [dx, dy] : it->second) {
        const auto x = offsetX + dx;
        const auto y = offsetY + dy;
        if (x < width_ && y < height_) {
            set(x, y, 1);
        }
    }
    return true;
}

bool boardsEqual(const Board& lhs, const Board& rhs) {
    return lhs.width() == rhs.width() && lhs.height() == rhs.height() && lhs.data() == rhs.data();
}

