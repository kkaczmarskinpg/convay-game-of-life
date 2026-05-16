#pragma once

#include "core/Board.hpp"

#include <string>

void saveBoardText(const Board& board, const std::string& path);
void saveBoardPGM(const Board& board, const std::string& path);
std::string framePath(const std::string& directory, int generation);

