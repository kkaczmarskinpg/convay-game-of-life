#include "core/Board.hpp"
#include "io/BoardWriter.hpp"

#include <exception>
#include <iostream>
#include <sstream>
#include <stdexcept>
#include <string>
#include <vector>

namespace {
struct Options {
    std::size_t width = 40;
    std::size_t height = 20;
    std::string output = "pattern.txt";
    std::string pattern;
    std::size_t offsetX = 0;
    std::size_t offsetY = 0;
    std::vector<std::pair<std::size_t, std::size_t>> cells;
    bool interactive = false;
};

std::string requireValue(int& i, int argc, char** argv, const std::string& flag) {
    if (i + 1 >= argc) {
        throw std::runtime_error("Missing value for " + flag);
    }
    return argv[++i];
}

void printUsage(const char* executable) {
    std::cout
        << "Usage: " << executable << " [options]\n"
        << "  --width N --height N\n"
        << "  --output path\n"
        << "  --pattern glider|blinker|toad|beacon|pulsar\n"
        << "  --offset-x N --offset-y N\n"
        << "  --cell X,Y              may be repeated\n"
        << "  --cells \"X,Y X,Y ...\"\n"
        << "  --interactive\n\n"
        << "Examples:\n"
        << "  " << executable << " --width 30 --height 20 --cell 1,1 --cell 2,2 --cell 3,2 --output my.txt\n"
        << "  " << executable << " --width 80 --height 40 --pattern pulsar --offset-x 10 --offset-y 10 --output pulsar.txt\n";
}

std::pair<std::size_t, std::size_t> parseCell(const std::string& text) {
    const auto comma = text.find(',');
    if (comma == std::string::npos) {
        throw std::runtime_error("Cell must use X,Y format: " + text);
    }
    return {std::stoull(text.substr(0, comma)), std::stoull(text.substr(comma + 1))};
}

void parseCellsList(const std::string& list, std::vector<std::pair<std::size_t, std::size_t>>& cells) {
    std::istringstream in(list);
    std::string token;
    while (in >> token) {
        cells.push_back(parseCell(token));
    }
}

Options parseArgs(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--width") options.width = std::stoull(requireValue(i, argc, argv, arg));
        else if (arg == "--height") options.height = std::stoull(requireValue(i, argc, argv, arg));
        else if (arg == "--output") options.output = requireValue(i, argc, argv, arg);
        else if (arg == "--pattern") options.pattern = requireValue(i, argc, argv, arg);
        else if (arg == "--offset-x") options.offsetX = std::stoull(requireValue(i, argc, argv, arg));
        else if (arg == "--offset-y") options.offsetY = std::stoull(requireValue(i, argc, argv, arg));
        else if (arg == "--cell") options.cells.push_back(parseCell(requireValue(i, argc, argv, arg)));
        else if (arg == "--cells") parseCellsList(requireValue(i, argc, argv, arg), options.cells);
        else if (arg == "--interactive") options.interactive = true;
        else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            std::exit(0);
        } else {
            throw std::runtime_error("Unknown argument: " + arg);
        }
    }
    return options;
}

void printBoard(const Board& board) {
    for (std::size_t y = 0; y < board.height(); ++y) {
        for (std::size_t x = 0; x < board.width(); ++x) {
            std::cout << (board.get(x, y) ? '#' : '.');
        }
        std::cout << '\n';
    }
}

void interactiveEdit(Board& board) {
    std::cout << "Interactive pattern maker\n"
              << "Commands: set x y | clear x y | toggle x y | print | done\n";
    printBoard(board);

    std::string command;
    while (true) {
        std::cout << "> ";
        if (!(std::cin >> command)) {
            break;
        }
        if (command == "done" || command == "quit" || command == "exit") {
            break;
        }
        if (command == "print") {
            printBoard(board);
            continue;
        }

        std::size_t x = 0;
        std::size_t y = 0;
        if (!(std::cin >> x >> y)) {
            throw std::runtime_error("Expected coordinates: x y");
        }
        if (x >= board.width() || y >= board.height()) {
            std::cout << "Coordinates outside board\n";
            continue;
        }
        if (command == "set") board.set(x, y, 1);
        else if (command == "clear") board.set(x, y, 0);
        else if (command == "toggle") board.set(x, y, board.get(x, y) ? 0 : 1);
        else std::cout << "Unknown command\n";
    }
}
}

int main(int argc, char** argv) {
    try {
        const Options options = parseArgs(argc, argv);
        Board board(options.width, options.height);

        if (!options.pattern.empty() && !board.placePattern(options.pattern, options.offsetX, options.offsetY)) {
            throw std::runtime_error("Unknown pattern: " + options.pattern);
        }

        for (const auto& [x, y] : options.cells) {
            if (x < board.width() && y < board.height()) {
                board.set(x, y, 1);
            }
        }

        if (options.interactive) {
            interactiveEdit(board);
        }

        saveBoardText(board, options.output);
        std::cout << "Saved pattern to " << options.output << '\n';
        std::cout << "Run it with:\n"
                  << "  ./build/game_of_life --engine seq --input " << options.output
                  << " --steps 200 --headless --benchmark\n";
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }
}

