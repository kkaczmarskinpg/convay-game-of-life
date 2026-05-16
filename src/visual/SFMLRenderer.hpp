#pragma once

#include "visual/Renderer.hpp"

#ifdef HAVE_SFML
#include <SFML/Graphics.hpp>
#endif

class SFMLRenderer : public Renderer {
public:
    SFMLRenderer(std::size_t width, std::size_t height);
    bool isOpen() const override;
    void handleEvents() override;
    void render(const Board& board, int generation, double lastStepMs) override;
    bool isPaused() const { return paused_; }
    bool consumeStepRequest();
    bool consumeResetRequest();
    bool consumeSaveRequest();

private:
    bool paused_{false};
    bool stepRequested_{false};
    bool resetRequested_{false};
    bool saveRequested_{false};
#ifdef HAVE_SFML
    sf::RenderWindow window_;
    sf::Image image_;
    sf::Texture texture_;
    sf::Sprite sprite_;
    unsigned scale_{1};
#endif
};

