#pragma once

#include "core/Board.hpp"
#include "core/Config.hpp"

#include <string>

class SimulationEngine {
public:
    virtual ~SimulationEngine() = default;
    virtual void initialize(const Config& config, const Board& initialBoard) = 0;
    virtual void step(Board& current, Board& next) = 0;
    virtual std::string name() const = 0;
};

