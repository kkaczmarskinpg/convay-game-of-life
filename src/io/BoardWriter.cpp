#include "io/BoardWriter.hpp"

#include <filesystem>
#include <fstream>
#include <iomanip>
#include <sstream>
#include <stdexcept>

void saveBoardText(const Board& board, const std::string& path) {
    if (std::filesystem::path(path).has_parent_path()) {
        std::filesystem::create_directories(std::filesystem::path(path).parent_path());
    }
    std::ofstream out(path);
    if (!out) {
        throw std::runtime_error("Cannot open board output: " + path);
    }
    out << board.width() << ' ' << board.height() << '\n';
    for (std::size_t y = 0; y < board.height(); ++y) {
        for (std::size_t x = 0; x < board.width(); ++x) {
            out << (board.get(x, y) ? '1' : '0');
        }
        out << '\n';
    }
}

void saveBoardPGM(const Board& board, const std::string& path) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        throw std::runtime_error("Cannot open PGM output: " + path);
    }
    out << "P5\n" << board.width() << ' ' << board.height() << "\n255\n";
    for (auto cell : board.data()) {
        const unsigned char pixel = cell ? 255 : 0;
        out.write(reinterpret_cast<const char*>(&pixel), 1);
    }
}

std::string framePath(const std::string& directory, int generation) {
    std::filesystem::create_directories(directory);
    std::ostringstream name;
    name << directory << "/frame_" << std::setw(6) << std::setfill('0') << generation << ".pgm";
    return name.str();
}
