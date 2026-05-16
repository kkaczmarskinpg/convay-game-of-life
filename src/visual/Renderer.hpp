#pragma once

#include "core/Board.hpp"

class Renderer {
public:
    virtual ~Renderer() = default;
    virtual bool isOpen() const = 0;
    virtual void handleEvents() = 0;
    virtual void render(const Board& board, int generation, double lastStepMs) = 0;
};

