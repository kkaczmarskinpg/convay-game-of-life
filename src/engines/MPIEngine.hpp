#pragma once

#include "engines/SimulationEngine.hpp"

#include <vector>

class MPIEngine : public SimulationEngine {
public:
    MPIEngine();
    ~MPIEngine() override;

    void initialize(const Config& config, const Board& initialBoard) override;
    void step(Board& current, Board& next) override;
    std::string name() const override { return "mpi"; }
    void syncBoardToRoot(Board& board) const;
    int rank() const { return rank_; }
    int size() const { return size_; }

private:
    std::size_t localRowsForRank(int rank) const;
    std::size_t startRowForRank(int rank) const;
    void exchangeHaloRows();

    Config config_{};
    std::size_t width_{0};
    std::size_t height_{0};
    std::size_t localRows_{0};
    int rank_{0};
    int size_{1};
    bool ownsMPI_{false};
    std::vector<uint8_t> localCurrent_;
    std::vector<uint8_t> localNext_;
};

