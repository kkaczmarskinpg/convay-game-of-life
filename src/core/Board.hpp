#pragma once

#include <cstddef>
#include <cstdint>
#include <string>
#include <vector>

class Board {
public:
    Board() = default;
    Board(std::size_t width, std::size_t height);

    void resize(std::size_t width, std::size_t height);
    std::size_t width() const { return width_; }
    std::size_t height() const { return height_; }
    std::size_t size() const { return cells_.size(); }

    uint8_t get(std::size_t x, std::size_t y) const;
    void set(std::size_t x, std::size_t y, uint8_t value);

    const std::vector<uint8_t>& data() const { return cells_; }
    std::vector<uint8_t>& data() { return cells_; }
    const uint8_t* raw() const { return cells_.data(); }
    uint8_t* raw() { return cells_.data(); }

    void randomize(double probability, uint64_t seed);
    void clear();
    bool placePattern(const std::string& patternName, std::size_t offsetX, std::size_t offsetY);

private:
    std::size_t index(std::size_t x, std::size_t y) const { return y * width_ + x; }

    std::size_t width_{0};
    std::size_t height_{0};
    std::vector<uint8_t> cells_;
};

bool boardsEqual(const Board& lhs, const Board& rhs);

