#include "core/MapGenerator.hpp"

#include <array>
#include <random>
#include <stdexcept>
#include <vector>

namespace pathforge {
namespace {

Position roomCell(Position room)
{
    return {room.row * 2, room.column * 2};
}

Position containingRoom(Position position)
{
    return {position.row / 2, position.column / 2};
}

void connectEndpoint(Grid& grid, Position endpoint)
{
    const Position room = roomCell(containingRoom(endpoint));
    grid.setTerrain({room.row, endpoint.column}, Terrain::Empty);
}

} // namespace

Grid generateRandomWalls(int rows, int columns, int densityPercent, std::uint32_t seed)
{
    if (densityPercent < 0 || densityPercent > 100) {
        throw std::invalid_argument("Wall density must be between 0 and 100");
    }

    Grid grid(rows, columns);
    std::mt19937 generator(seed);
    std::uniform_int_distribution<int> percent(0, 99);
    for (int row = 0; row < grid.rows(); ++row) {
        for (int column = 0; column < grid.columns(); ++column) {
            if (percent(generator) < densityPercent) {
                grid.setTerrain({row, column}, Terrain::Wall);
            }
        }
    }
    return grid;
}

Grid generateMaze(int rows, int columns, std::uint32_t seed)
{
    Grid grid(rows, columns);
    for (int row = 0; row < grid.rows(); ++row) {
        for (int column = 0; column < grid.columns(); ++column) {
            grid.setTerrain({row, column}, Terrain::Wall);
        }
    }

    const int roomRows = (rows - 1) / 2 + 1;
    const int roomColumns = (columns - 1) / 2 + 1;
    const auto stride = static_cast<std::size_t>(roomColumns);
    const auto roomIndex = [stride](Position room) {
        return static_cast<std::size_t>(room.row) * stride + static_cast<std::size_t>(room.column);
    };
    std::vector<bool> visited(static_cast<std::size_t>(roomRows) * stride, false);
    const Position first = containingRoom(grid.start());
    std::vector<Position> stack{first};
    visited[roomIndex(first)] = true;
    grid.setTerrain(roomCell(first), Terrain::Empty);

    std::mt19937 generator(seed);
    // The stack retains the current DFS branch so a dead end can backtrack.
    while (!stack.empty()) {
        const auto [row, column] = stack.back();
        const std::array<Position, 4> neighbors{{
            {row - 1, column}, {row + 1, column}, {row, column - 1}, {row, column + 1},
        }};
        std::array<Position, 4> choices{};
        std::size_t count = 0;
        for (const Position next : neighbors) {
            if (next.row >= 0 && next.row < roomRows && next.column >= 0 &&
                next.column < roomColumns && !visited[roomIndex(next)]) {
                choices[count++] = next;
            }
        }
        if (count == 0) {
            stack.pop_back();
            continue;
        }

        const Position next = choices[std::uniform_int_distribution<std::size_t>(0, count - 1)(generator)];
        const Position passage{row + next.row, column + next.column};
        grid.setTerrain(passage, Terrain::Empty);
        grid.setTerrain(roomCell(next), Terrain::Empty);
        visited[roomIndex(next)] = true;
        stack.push_back(next);
    }

    connectEndpoint(grid, grid.start());
    connectEndpoint(grid, grid.destination());
    return grid;
}

} // namespace pathforge
