#include "core/Board.hpp"
#include "io/BoardLoader.hpp"
#include "io/BoardWriter.hpp"

#include <SFML/Graphics.hpp>

#include <algorithm>
#include <exception>
#include <iostream>
#include <stdexcept>
#include <string>

namespace {
struct Options {
    std::size_t width = 80;
    std::size_t height = 50;
    unsigned cellSize = 12;
    std::string input;
    std::string output = "patterns/painted.txt";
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
        << "  --cell-size N\n"
        << "  --input path\n"
        << "  --output path\n\n"
        << "Mouse:\n"
        << "  left button   paint live cells\n"
        << "  right button  erase cells\n"
        << "  middle button toggle cells\n\n"
        << "Keys:\n"
        << "  S save, C clear, G grid, Esc close\n";
}

Options parseArgs(int argc, char** argv) {
    Options options;
    for (int i = 1; i < argc; ++i) {
        const std::string arg = argv[i];
        if (arg == "--width") options.width = std::stoull(requireValue(i, argc, argv, arg));
        else if (arg == "--height") options.height = std::stoull(requireValue(i, argc, argv, arg));
        else if (arg == "--cell-size") options.cellSize = static_cast<unsigned>(std::stoul(requireValue(i, argc, argv, arg)));
        else if (arg == "--input") options.input = requireValue(i, argc, argv, arg);
        else if (arg == "--output") options.output = requireValue(i, argc, argv, arg);
        else if (arg == "--help" || arg == "-h") {
            printUsage(argv[0]);
            std::exit(0);
        } else {
            throw std::runtime_error("Unknown argument: " + arg);
        }
    }
    options.cellSize = std::clamp(options.cellSize, 2U, 64U);
    return options;
}

void updateTitle(sf::RenderWindow& window, const Options& options, bool grid, bool dirty) {
    window.setTitle("Pattern Painter | " + std::to_string(options.width) + "x" +
                    std::to_string(options.height) + " | " +
                    (grid ? "grid on" : "grid off") + " | " +
                    (dirty ? "unsaved" : "saved") + " | S save");
}

bool cellFromMouse(const sf::RenderWindow& window, const Board& board, unsigned cellSize,
                   std::size_t& x, std::size_t& y) {
    const auto mouse = sf::Mouse::getPosition(window);
    if (mouse.x < 0 || mouse.y < 0) {
        return false;
    }
    x = static_cast<std::size_t>(mouse.x) / cellSize;
    y = static_cast<std::size_t>(mouse.y) / cellSize;
    return x < board.width() && y < board.height();
}

bool applyBrush(Board& board, const sf::RenderWindow& window, unsigned cellSize,
                sf::Mouse::Button button, std::size_t& lastX, std::size_t& lastY) {
    std::size_t x = 0;
    std::size_t y = 0;
    if (!cellFromMouse(window, board, cellSize, x, y)) {
        return false;
    }
    if (x == lastX && y == lastY) {
        return false;
    }
    lastX = x;
    lastY = y;

    if (button == sf::Mouse::Left) {
        board.set(x, y, 1);
    } else if (button == sf::Mouse::Right) {
        board.set(x, y, 0);
    } else if (button == sf::Mouse::Middle) {
        board.set(x, y, board.get(x, y) ? 0 : 1);
    }
    return true;
}

void drawBoard(sf::RenderWindow& window, const Board& board, unsigned cellSize, bool grid) {
    window.clear(sf::Color(14, 16, 20));

    sf::RectangleShape cell(sf::Vector2f(static_cast<float>(cellSize), static_cast<float>(cellSize)));
    cell.setFillColor(sf::Color(232, 241, 250));
    for (std::size_t y = 0; y < board.height(); ++y) {
        for (std::size_t x = 0; x < board.width(); ++x) {
            if (!board.get(x, y)) {
                continue;
            }
            cell.setPosition(static_cast<float>(x * cellSize), static_cast<float>(y * cellSize));
            window.draw(cell);
        }
    }

    if (grid && cellSize >= 5) {
        sf::VertexArray lines(sf::Lines);
        const auto gridColor = sf::Color(48, 53, 62);
        const auto pixelWidth = static_cast<float>(board.width() * cellSize);
        const auto pixelHeight = static_cast<float>(board.height() * cellSize);
        for (std::size_t x = 0; x <= board.width(); ++x) {
            const auto px = static_cast<float>(x * cellSize);
            lines.append(sf::Vertex(sf::Vector2f(px, 0.0f), gridColor));
            lines.append(sf::Vertex(sf::Vector2f(px, pixelHeight), gridColor));
        }
        for (std::size_t y = 0; y <= board.height(); ++y) {
            const auto py = static_cast<float>(y * cellSize);
            lines.append(sf::Vertex(sf::Vector2f(0.0f, py), gridColor));
            lines.append(sf::Vertex(sf::Vector2f(pixelWidth, py), gridColor));
        }
        window.draw(lines);
    }

    window.display();
}
}

int main(int argc, char** argv) {
    try {
        Options options = parseArgs(argc, argv);
        Board board = options.input.empty() ? Board(options.width, options.height) : loadBoardText(options.input);
        options.width = board.width();
        options.height = board.height();

        sf::RenderWindow window(
            sf::VideoMode(static_cast<unsigned>(options.width * options.cellSize),
                          static_cast<unsigned>(options.height * options.cellSize)),
            "Pattern Painter");
        window.setFramerateLimit(60);

        bool grid = true;
        bool dirty = true;
        bool painting = false;
        sf::Mouse::Button activeButton = sf::Mouse::Left;
        std::size_t lastX = board.width();
        std::size_t lastY = board.height();
        updateTitle(window, options, grid, dirty);

        while (window.isOpen()) {
            sf::Event event{};
            while (window.pollEvent(event)) {
                if (event.type == sf::Event::Closed) {
                    window.close();
                } else if (event.type == sf::Event::MouseButtonPressed) {
                    painting = true;
                    activeButton = event.mouseButton.button;
                    lastX = board.width();
                    lastY = board.height();
                    dirty = applyBrush(board, window, options.cellSize, activeButton, lastX, lastY) || dirty;
                } else if (event.type == sf::Event::MouseButtonReleased) {
                    painting = false;
                    lastX = board.width();
                    lastY = board.height();
                } else if (event.type == sf::Event::KeyPressed) {
                    if (event.key.code == sf::Keyboard::Escape) {
                        window.close();
                    } else if (event.key.code == sf::Keyboard::S) {
                        saveBoardText(board, options.output);
                        dirty = false;
                        std::cout << "Saved pattern to " << options.output << '\n';
                    } else if (event.key.code == sf::Keyboard::C) {
                        board.clear();
                        dirty = true;
                    } else if (event.key.code == sf::Keyboard::G) {
                        grid = !grid;
                    }
                    updateTitle(window, options, grid, dirty);
                }
            }

            if (painting && applyBrush(board, window, options.cellSize, activeButton, lastX, lastY)) {
                dirty = true;
                updateTitle(window, options, grid, dirty);
            }

            drawBoard(window, board, options.cellSize, grid);
        }

        if (dirty) {
            saveBoardText(board, options.output);
            std::cout << "Saved pattern to " << options.output << '\n';
        }
        return 0;
    } catch (const std::exception& ex) {
        std::cerr << "Error: " << ex.what() << '\n';
        return 1;
    }
}

