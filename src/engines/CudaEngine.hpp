#pragma once

#include "engines/SimulationEngine.hpp"

#ifdef HAVE_CUDA
class CudaEngine : public SimulationEngine {
public:
    CudaEngine();
    ~CudaEngine() override;

    void initialize(const Config& config, const Board& initialBoard) override;
    void step(Board& current, Board& next) override;
    std::string name() const override { return "cuda"; }
    void download(Board& board) const;

private:
    Config config_{};
    std::size_t width_{0};
    std::size_t height_{0};
    uint8_t* dCurrent_{nullptr};
    uint8_t* dNext_{nullptr};
    int generation_{0};
};
#else
#include <stdexcept>
class CudaEngine : public SimulationEngine {
public:
    CudaEngine() { throw std::runtime_error("CUDA backend was not compiled. Reconfigure with ENABLE_CUDA=ON and CUDA installed."); }
    void initialize(const Config&, const Board&) override {}
    void step(Board&, Board&) override {}
    std::string name() const override { return "cuda"; }
    void download(Board&) const {}
};
#endif

