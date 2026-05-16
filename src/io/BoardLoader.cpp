#include "io/BoardLoader.hpp"

#include <fstream>
#include <stdexcept>

Board loadBoardText(const std::string& path) {
    std::ifstream in(path);
    if (!in) {
        throw std::runtime_error("Cannot open board input: " + path);
    }
    std::size_t width = 0;
    std::size_t height = 0;
    in >> width >> height;
    Board board(width, height);
    char c = 0;
    for (std::size_t y = 0; y < height; ++y) {
        for (std::size_t x = 0; x < width; ++x) {
            in >> c;
            board.set(x, y, c == '1' ? 1 : 0);
        }
    }
    return board;
}

