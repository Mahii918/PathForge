#pragma once

#include "core/Grid.hpp"

#include <cstdint>

namespace pathforge {

Grid generateRandomWalls(int rows, int columns, int densityPercent, std::uint32_t seed);
Grid generateMaze(int rows, int columns, std::uint32_t seed);

} // namespace pathforge
