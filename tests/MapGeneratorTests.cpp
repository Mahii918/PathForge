#include "algorithms/Pathfinder.hpp"
#include "core/MapGenerator.hpp"

#include <array>
#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace {

using namespace pathforge;

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

bool sameTerrain(const Grid& first, const Grid& second)
{
    if (first.rows() != second.rows() || first.columns() != second.columns() ||
        first.start() != second.start() || first.destination() != second.destination()) {
        return false;
    }
    for (int row = 0; row < first.rows(); ++row) {
        for (int column = 0; column < first.columns(); ++column) {
            const Position position{row, column};
            if (first.at(position).terrain != second.at(position).terrain) {
                return false;
            }
        }
    }
    return true;
}

void testRandomWalls()
{
    constexpr int rows = 30;
    constexpr int columns = 40;
    constexpr std::uint32_t seed = 42;
    const Grid reference = generateRandomWalls(rows, columns, 30, seed);
    require(sameTerrain(reference, generateRandomWalls(rows, columns, 30, seed)),
            "Random walls must reproduce the same seed");
    require(!sameTerrain(reference, generateRandomWalls(rows, columns, 30, seed + 1)),
            "Different random seeds should change this fixture");
    require(!sameTerrain(reference, generateRandomWalls(rows, columns, 60, seed)),
            "Changing density should change this fixture");
    require(sameTerrain(Grid(rows, columns), generateRandomWalls(rows, columns, 0, seed)),
            "Zero density is an empty map");

    const Grid blocked = generateRandomWalls(rows, columns, 100, seed);
    require(blocked.isPassable(blocked.start()) && blocked.isPassable(blocked.destination()) &&
            !AStar{}.search(blocked).found, "Full density blocks every cell except the endpoints");
    try {
        generateRandomWalls(rows, columns, 101, seed);
        throw std::runtime_error("Invalid density should throw");
    } catch (const std::invalid_argument&) {
    }
}

void testMazes()
{
    const auto expectConnected = [](int rows, int columns, std::uint32_t seed) {
        const Grid maze = generateMaze(rows, columns, seed);
        const Grid empty(rows, columns);
        require(maze.start() == empty.start() && maze.destination() == empty.destination(),
                "Maze keeps the default endpoints");
        const auto route = Dijkstra{}.search(maze);
        require(route.found, "Maze endpoints must be connected");
        for (const Position position : route.path) {
            require(maze.isPassable(position) && maze.at(position).movementCost == 1,
                    "Maze route uses open cells with normal costs");
        }
    };

    constexpr std::array<Position, 9> dimensions{{
        {1, 1}, {1, 8}, {8, 1}, {2, 2}, {8, 8}, {8, 9}, {9, 8}, {31, 41}, {60, 80},
    }};
    for (const auto [rows, columns] : dimensions) {
        for (std::uint32_t seed = 0; seed < 12; ++seed) {
            expectConnected(rows, columns, seed);
        }
    }
    const Grid reference = generateMaze(30, 40, 91);
    require(sameTerrain(reference, generateMaze(30, 40, 91)), "Maze should reproduce the same seed");
    require(!sameTerrain(reference, generateMaze(30, 40, 92)), "Different maze seeds should change the map");
    require(!sameTerrain(reference, Grid(30, 40)), "A maze should include walls");
}

} // namespace

int main()
{
    try {
        testRandomWalls();
        testMazes();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
