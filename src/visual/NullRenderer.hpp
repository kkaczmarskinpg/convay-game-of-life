#pragma once

#include "visual/Renderer.hpp"

class NullRenderer : public Renderer {
public:
    bool isOpen() const override { return true; }
    void handleEvents() override {}
    void render(const Board&, int, double) override {}
};

