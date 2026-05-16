#include "visual/SFMLRenderer.hpp"

#include <algorithm>
#include <stdexcept>
#include <string>

SFMLRenderer::SFMLRenderer(std::size_t width, std::size_t height) {
#ifdef HAVE_SFML
    scale_ = static_cast<unsigned>(std::max<std::size_t>(1, std::min(12UL, 900UL / std::max<std::size_t>(1, std::max(width, height)))));
    window_.create(sf::VideoMode(static_cast<unsigned>(width * scale_), static_cast<unsigned>(height * scale_)),
                   "Game of Life");
    window_.setFramerateLimit(60);
    image_.create(static_cast<unsigned>(width), static_cast<unsigned>(height), sf::Color::Black);
    texture_.create(static_cast<unsigned>(width), static_cast<unsigned>(height));
    sprite_.setTexture(texture_);
    sprite_.setScale(static_cast<float>(scale_), static_cast<float>(scale_));
#else
    (void)width;
    (void)height;
    throw std::runtime_error("SFML renderer was not compiled. Reconfigure with ENABLE_SFML=ON and SFML installed.");
#endif
}

bool SFMLRenderer::isOpen() const {
#ifdef HAVE_SFML
    return window_.isOpen();
#else
    return false;
#endif
}

void SFMLRenderer::handleEvents() {
#ifdef HAVE_SFML
    sf::Event event{};
    while (window_.pollEvent(event)) {
        if (event.type == sf::Event::Closed) window_.close();
        if (event.type == sf::Event::KeyPressed) {
            if (event.key.code == sf::Keyboard::Escape) window_.close();
            if (event.key.code == sf::Keyboard::Space) paused_ = !paused_;
            if (event.key.code == sf::Keyboard::N) stepRequested_ = true;
            if (event.key.code == sf::Keyboard::R) resetRequested_ = true;
            if (event.key.code == sf::Keyboard::S) saveRequested_ = true;
        }
    }
#endif
}

void SFMLRenderer::render(const Board& board, int generation, double lastStepMs) {
#ifdef HAVE_SFML
    for (std::size_t y = 0; y < board.height(); ++y) {
        for (std::size_t x = 0; x < board.width(); ++x) {
            const auto alive = board.get(x, y) != 0;
            image_.setPixel(static_cast<unsigned>(x), static_cast<unsigned>(y),
                            alive ? sf::Color(235, 245, 255) : sf::Color(8, 10, 14));
        }
    }
    texture_.update(image_);
    window_.setTitle("Game of Life | gen " + std::to_string(generation) +
                     " | step " + std::to_string(lastStepMs) + " ms");
    window_.clear();
    window_.draw(sprite_);
    window_.display();
#else
    (void)board;
    (void)generation;
    (void)lastStepMs;
#endif
}

bool SFMLRenderer::consumeStepRequest() {
    const bool value = stepRequested_;
    stepRequested_ = false;
    return value;
}

bool SFMLRenderer::consumeResetRequest() {
    const bool value = resetRequested_;
    resetRequested_ = false;
    return value;
}

bool SFMLRenderer::consumeSaveRequest() {
    const bool value = saveRequested_;
    saveRequested_ = false;
    return value;
}

