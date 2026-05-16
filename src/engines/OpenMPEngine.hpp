#pragma once

#include "engines/SimulationEngine.hpp"

class OpenMPEngine : public SimulationEngine {
public:
    void initialize(const Config& config, const Board& initialBoard) override;
    void step(Board& current, Board& next) override;
    std::string name() const override { return "openmp"; }

private:
    int threads_{0};
};

