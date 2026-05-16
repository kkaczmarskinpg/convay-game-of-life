#include "engines/MPIEngine.hpp"

#include "core/Rules.hpp"

#include <algorithm>
#include <stdexcept>

#ifdef HAVE_MPI
#include <mpi.h>
#endif

MPIEngine::MPIEngine() {
#ifdef HAVE_MPI
    int initialized = 0;
    MPI_Initialized(&initialized);
    if (!initialized) {
        int argc = 0;
        char** argv = nullptr;
        MPI_Init(&argc, &argv);
        ownsMPI_ = true;
    }
    MPI_Comm_rank(MPI_COMM_WORLD, &rank_);
    MPI_Comm_size(MPI_COMM_WORLD, &size_);
#else
    throw std::runtime_error("MPI backend was not compiled. Reconfigure with ENABLE_MPI=ON and MPI installed.");
#endif
}

MPIEngine::~MPIEngine() {
#ifdef HAVE_MPI
    int finalized = 0;
    MPI_Finalized(&finalized);
    if (ownsMPI_ && !finalized) {
        MPI_Finalize();
    }
#endif
}

std::size_t MPIEngine::localRowsForRank(int rank) const {
    const auto base = height_ / static_cast<std::size_t>(size_);
    const auto rem = height_ % static_cast<std::size_t>(size_);
    return base + (static_cast<std::size_t>(rank) < rem ? 1 : 0);
}

std::size_t MPIEngine::startRowForRank(int rank) const {
    std::size_t start = 0;
    for (int r = 0; r < rank; ++r) {
        start += localRowsForRank(r);
    }
    return start;
}

void MPIEngine::initialize(const Config& config, const Board& initialBoard) {
#ifdef HAVE_MPI
    config_ = config;
    width_ = initialBoard.width();
    height_ = initialBoard.height();
    localRows_ = localRowsForRank(rank_);
    localCurrent_.assign((localRows_ + 2) * width_, 0);
    localNext_.assign((localRows_ + 2) * width_, 0);

    if (rank_ == 0) {
        for (int r = 0; r < size_; ++r) {
            const auto rows = localRowsForRank(r);
            const auto start = startRowForRank(r);
            if (r == 0) {
                for (std::size_t y = 0; y < rows; ++y) {
                    std::copy_n(initialBoard.raw() + (start + y) * width_, width_,
                                localCurrent_.begin() + (y + 1) * width_);
                }
            } else {
                MPI_Send(initialBoard.raw() + start * width_, static_cast<int>(rows * width_),
                         MPI_UNSIGNED_CHAR, r, 10, MPI_COMM_WORLD);
            }
        }
    } else {
        MPI_Recv(localCurrent_.data() + width_, static_cast<int>(localRows_ * width_),
                 MPI_UNSIGNED_CHAR, 0, 10, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    }
#endif
}

void MPIEngine::exchangeHaloRows() {
#ifdef HAVE_MPI
    const int up = rank_ == 0 ? MPI_PROC_NULL : rank_ - 1;
    const int down = rank_ == size_ - 1 ? MPI_PROC_NULL : rank_ + 1;

    // MPI halo exchange: send local border rows and receive ghost rows.
    MPI_Sendrecv(localCurrent_.data() + width_, static_cast<int>(width_), MPI_UNSIGNED_CHAR, up, 20,
                 localCurrent_.data() + (localRows_ + 1) * width_, static_cast<int>(width_),
                 MPI_UNSIGNED_CHAR, down, 20, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
    MPI_Sendrecv(localCurrent_.data() + localRows_ * width_, static_cast<int>(width_), MPI_UNSIGNED_CHAR, down, 21,
                 localCurrent_.data(), static_cast<int>(width_), MPI_UNSIGNED_CHAR, up, 21,
                 MPI_COMM_WORLD, MPI_STATUS_IGNORE);
#endif
}

void MPIEngine::step(Board& current, Board&) {
#ifdef HAVE_MPI
    exchangeHaloRows();
    std::fill(localNext_.begin(), localNext_.end(), 0);

    for (std::size_t ly = 1; ly <= localRows_; ++ly) {
        for (std::size_t x = 0; x < width_; ++x) {
            int neighbours = 0;
            for (int dy = -1; dy <= 1; ++dy) {
                for (int dx = -1; dx <= 1; ++dx) {
                    if (dx == 0 && dy == 0) continue;
                    const auto nx = static_cast<long long>(x) + dx;
                    const auto ny = static_cast<long long>(ly) + dy;
                    if (nx >= 0 && nx < static_cast<long long>(width_)) {
                        neighbours += localCurrent_[static_cast<std::size_t>(ny) * width_ +
                                                     static_cast<std::size_t>(nx)];
                    }
                }
            }
            localNext_[ly * width_ + x] = rules::nextState(localCurrent_[ly * width_ + x], neighbours);
        }
    }
    localCurrent_.swap(localNext_);

    if (config_.visual || (config_.saveEvery > 0)) {
        syncBoardToRoot(current);
    }
#endif
}

void MPIEngine::syncBoardToRoot(Board& board) const {
#ifdef HAVE_MPI
    if (rank_ == 0) {
        board.resize(width_, height_);
        for (std::size_t y = 0; y < localRows_; ++y) {
            std::copy_n(localCurrent_.data() + (y + 1) * width_, width_, board.raw() + y * width_);
        }
        for (int r = 1; r < size_; ++r) {
            const auto rows = localRowsForRank(r);
            const auto start = startRowForRank(r);
            MPI_Recv(board.raw() + start * width_, static_cast<int>(rows * width_), MPI_UNSIGNED_CHAR,
                     r, 30, MPI_COMM_WORLD, MPI_STATUS_IGNORE);
        }
    } else {
        MPI_Send(localCurrent_.data() + width_, static_cast<int>(localRows_ * width_),
                 MPI_UNSIGNED_CHAR, 0, 30, MPI_COMM_WORLD);
    }
#endif
}
