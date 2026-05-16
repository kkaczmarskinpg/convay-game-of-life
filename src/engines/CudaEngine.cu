#include "engines/CudaEngine.hpp"

#ifdef HAVE_CUDA
#include <cuda_runtime.h>

#include <stdexcept>
#include <string>
#include <utility>

namespace {
void checkCuda(cudaError_t status, const char* what) {
    if (status != cudaSuccess) {
        throw std::runtime_error(std::string(what) + ": " + cudaGetErrorString(status));
    }
}

__device__ uint8_t nextStateDevice(uint8_t current, int neighbours) {
    return current ? ((neighbours == 2 || neighbours == 3) ? 1 : 0) : (neighbours == 3 ? 1 : 0);
}

// Future bit-packed backend can keep this kernel boundary and replace CellStorage
// with word-oriented loads while preserving the double-buffered engine contract.
__global__ void lifeKernelShared(const uint8_t* current, uint8_t* next, int width, int height) {
    extern __shared__ uint8_t tile[];
    const int blockW = blockDim.x + 2;
    const int tx = threadIdx.x;
    const int ty = threadIdx.y;
    const int x = blockIdx.x * blockDim.x + tx;
    const int y = blockIdx.y * blockDim.y + ty;
    const int local = (ty + 1) * blockW + (tx + 1);

    tile[local] = (x < width && y < height) ? current[y * width + x] : 0;

    if (tx == 0) tile[(ty + 1) * blockW] = (x > 0 && y < height) ? current[y * width + x - 1] : 0;
    if (tx == blockDim.x - 1) tile[(ty + 1) * blockW + tx + 2] =
        (x + 1 < width && y < height) ? current[y * width + x + 1] : 0;
    if (ty == 0) tile[tx + 1] = (y > 0 && x < width) ? current[(y - 1) * width + x] : 0;
    if (ty == blockDim.y - 1) tile[(ty + 2) * blockW + tx + 1] =
        (y + 1 < height && x < width) ? current[(y + 1) * width + x] : 0;

    if (tx == 0 && ty == 0) tile[0] = (x > 0 && y > 0) ? current[(y - 1) * width + x - 1] : 0;
    if (tx == blockDim.x - 1 && ty == 0) tile[tx + 2] =
        (x + 1 < width && y > 0) ? current[(y - 1) * width + x + 1] : 0;
    if (tx == 0 && ty == blockDim.y - 1) tile[(ty + 2) * blockW] =
        (x > 0 && y + 1 < height) ? current[(y + 1) * width + x - 1] : 0;
    if (tx == blockDim.x - 1 && ty == blockDim.y - 1) tile[(ty + 2) * blockW + tx + 2] =
        (x + 1 < width && y + 1 < height) ? current[(y + 1) * width + x + 1] : 0;

    __syncthreads();

    if (x >= width || y >= height) return;
    int neighbours = 0;
    for (int dy = -1; dy <= 1; ++dy) {
        for (int dx = -1; dx <= 1; ++dx) {
            if (dx == 0 && dy == 0) continue;
            neighbours += tile[(ty + 1 + dy) * blockW + tx + 1 + dx];
        }
    }
    next[y * width + x] = nextStateDevice(tile[local], neighbours);
}
}

CudaEngine::CudaEngine() = default;

CudaEngine::~CudaEngine() {
    cudaFree(dCurrent_);
    cudaFree(dNext_);
}

void CudaEngine::initialize(const Config& config, const Board& initialBoard) {
    config_ = config;
    width_ = initialBoard.width();
    height_ = initialBoard.height();
    const auto bytes = width_ * height_ * sizeof(uint8_t);
    checkCuda(cudaMalloc(&dCurrent_, bytes), "cudaMalloc current");
    checkCuda(cudaMalloc(&dNext_, bytes), "cudaMalloc next");
    checkCuda(cudaMemcpy(dCurrent_, initialBoard.raw(), bytes, cudaMemcpyHostToDevice), "cudaMemcpy H2D");
}

void CudaEngine::step(Board& current, Board&) {
    const int block = config_.cudaBlockSize > 0 ? config_.cudaBlockSize : 16;
    const dim3 threads(block, block);
    const dim3 grid((static_cast<unsigned>(width_) + threads.x - 1) / threads.x,
                    (static_cast<unsigned>(height_) + threads.y - 1) / threads.y);
    const std::size_t sharedBytes = (threads.x + 2) * (threads.y + 2) * sizeof(uint8_t);
    lifeKernelShared<<<grid, threads, sharedBytes>>>(dCurrent_, dNext_, static_cast<int>(width_), static_cast<int>(height_));
    checkCuda(cudaGetLastError(), "CUDA kernel launch");
    checkCuda(cudaDeviceSynchronize(), "CUDA kernel synchronize");
    std::swap(dCurrent_, dNext_);
    ++generation_;
    if (config_.visual && generation_ % config_.renderEvery == 0) {
        download(current);
    }
}

void CudaEngine::download(Board& board) const {
    board.resize(width_, height_);
    checkCuda(cudaMemcpy(board.raw(), dCurrent_, width_ * height_ * sizeof(uint8_t), cudaMemcpyDeviceToHost),
              "cudaMemcpy D2H");
}
#endif
