#include "core/Rules.hpp"

namespace rules {
uint8_t nextState(uint8_t current, int liveNeighbours) {
    if (current) {
        return (liveNeighbours == 2 || liveNeighbours == 3) ? 1 : 0;
    }
    return liveNeighbours == 3 ? 1 : 0;
}
}

