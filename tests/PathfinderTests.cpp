#include "algorithms/Pathfinder.hpp"

#include <array>
#include <cstdlib>
#include <iostream>
#include <limits>
#include <optional>
#include <random>
#include <stdexcept>

namespace {

using namespace pathforge;

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

int manhattanDistance(Position left, Position right)
{
    return std::abs(left.row - right.row) + std::abs(left.column - right.column);
}

void verifyRoute(const Grid& grid, const SearchResult& result, std::optional<PathCost> expectedCost)
{
    require(result.found == expectedCost.has_value(), "Unexpected reachability");
    if (!result.found) {
        require(result.path.empty() && result.totalCost == 0 && result.pathLength() == 0,
                "Unreachable result contains route data");
        return;
    }

    require(!result.path.empty() && result.path.front() == grid.start() &&
            result.path.back() == grid.destination(), "Incorrect path endpoints");
    require(result.pathLength() == result.path.size() - 1, "Incorrect move count");
    PathCost calculatedCost = 0;
    for (std::size_t index = 0; index < result.path.size(); ++index) {
        const Position current = result.path[index];
        require(grid.isPassable(current), "Route includes a wall or invalid coordinate");
        if (index > 0) {
            require(manhattanDistance(result.path[index - 1], current) == 1,
                    "Non-adjacent cells in route");
            calculatedCost += grid.at(current).movementCost;
        }
    }
    require(calculatedCost == result.totalCost, "Incorrect sum of entering costs");
    require(calculatedCost == *expectedCost, "Path is not optimal");
}

void verifyBoth(const Grid& grid, std::optional<PathCost> expectedCost,
                std::optional<std::size_t> expectedLength = std::nullopt)
{
    const Dijkstra dijkstra;
    const AStar aStar;
    const std::array<const Pathfinder*, 2> algorithms{&dijkstra, &aStar};
    for (const Pathfinder* algorithm : algorithms) {
        const SearchResult result = algorithm->search(grid);
        verifyRoute(grid, result, expectedCost);
        if (expectedLength) {
            require(result.pathLength() == *expectedLength, "Unexpected shortest-path length");
        }
    }
}

void testKnownRoutes()
{
    verifyBoth(Grid(1, 1), 0, 0);
    verifyBoth(Grid(1, 2), 1, 1);
    verifyBoth(Grid(), 19, 19);

    Grid diagonal(2, 2);
    require(diagonal.setStart({0, 0}), "Set diagonal fixture start");
    verifyBoth(diagonal, 2, 2);
    require(diagonal.setTerrain({0, 1}, Terrain::Wall) &&
            diagonal.setTerrain({1, 0}, Terrain::Wall), "Block neighbors of destination");
    verifyBoth(diagonal, std::nullopt);

    Grid divided(5, 9);
    for (int row = 0; row < divided.rows(); ++row) {
        require(divided.setTerrain({row, 4}, Terrain::Wall), "Build dividing wall");
    }
    verifyBoth(divided, std::nullopt);
    require(divided.setTerrain({1, 4}, Terrain::Empty), "Open a gap in the dividing wall");
    verifyBoth(divided, 6, 6);
    verifyBoth(Grid(150, 200), 99, 99);
}

void testWeightedRoutes()
{
    Grid grid(3, 5);
    require(grid.setMovementCost(grid.start(), 5) &&
            grid.setMovementCost({1, 2}, 10) &&
            grid.setMovementCost(grid.destination(), 3), "Set entering costs");
    require(!grid.setMovementCost({-1, 0}, 3) &&
            !grid.setMovementCost({0, 0}, -1), "Reject invalid entering costs");
    verifyBoth(grid, 6, 4);

    require(grid.setMovementCost({0, 1}, 0) && grid.setMovementCost({0, 2}, 0) &&
            grid.setMovementCost({0, 3}, 0), "Set zero-cost detour");
    verifyBoth(grid, 3, 4);
    require(grid.setMovementCost(grid.destination(), 0), "Set zero-cost destination");
    verifyBoth(grid, 0, 4);

    Grid highCost(1, 3);
    constexpr int maxCellCost = std::numeric_limits<int>::max();
    for (int column = 0; column < highCost.columns(); ++column) {
        require(highCost.setMovementCost({0, column}, maxCellCost), "Set high entering cost");
    }
    verifyBoth(highCost, 2 * static_cast<PathCost>(maxCellCost), 2);
}

// Independent reference for small maps. Relax every possible edge until costs stabilize.
std::optional<PathCost> referenceCost(const Grid& grid)
{
    const int cellCount = grid.rows() * grid.columns();
    const auto index = [&grid](Position position) {
        return static_cast<std::size_t>(position.row * grid.columns() + position.column);
    };
    constexpr PathCost unreachable = std::numeric_limits<PathCost>::max();
    std::vector<PathCost> costs(static_cast<std::size_t>(cellCount), unreachable);
    costs[index(grid.start())] = 0;
    for (int pass = 0; pass < cellCount - 1; ++pass) {
        bool changed = false;
        for (int row = 0; row < grid.rows(); ++row) {
            for (int column = 0; column < grid.columns(); ++column) {
                const Position from{row, column};
                const PathCost fromCost = costs[index(from)];
                if (fromCost == unreachable) {
                    continue;
                }
                const std::array<Position, 4> neighbors{{
                    {row, column - 1}, {row, column + 1}, {row - 1, column}, {row + 1, column},
                }};
                for (const Position to : neighbors) {
                    if (grid.isPassable(to)) {
                        const PathCost candidate = fromCost + grid.at(to).movementCost;
                        if (candidate < costs[index(to)]) {
                            costs[index(to)] = candidate;
                            changed = true;
                        }
                    }
                }
            }
        }
        if (!changed) {
            break;
        }
    }
    const PathCost goalCost = costs[index(grid.destination())];
    return goalCost == unreachable ? std::nullopt : std::optional<PathCost>{goalCost};
}

void testRandomizedMaps()
{
    std::mt19937 generator(90210);
    constexpr std::array<int, 4> weights{1, 3, 5, 10};
    for (int iteration = 0; iteration < 100; ++iteration) {
        Grid grid(9, 12);
        for (int row = 0; row < grid.rows(); ++row) {
            for (int column = 0; column < grid.columns(); ++column) {
                const Position cell{row, column};
                if (generator() % 4 == 0 && grid.setTerrain(cell, Terrain::Wall)) {
                    continue;
                }
                require(grid.setMovementCost(cell, weights[generator() % weights.size()]),
                        "Populate random entering costs");
            }
        }
        verifyBoth(grid, referenceCost(grid));
    }
}

void testRepeatedSearch()
{
    Grid grid(1, 3);
    const Dijkstra dijkstra;
    const AStar aStar;
    const std::array<const Pathfinder*, 2> algorithms{&dijkstra, &aStar};
    for (const Pathfinder* algorithm : algorithms) {
        verifyRoute(grid, algorithm->search(grid), 2);
        require(grid.setTerrain({0, 1}, Terrain::Wall), "Block the route");
        verifyRoute(grid, algorithm->search(grid), std::nullopt);
        require(grid.setTerrain({0, 1}, Terrain::Empty), "Restore the route");
        verifyRoute(grid, algorithm->search(grid), 2);
    }
}

} // namespace

int main()
{
    try {
        testKnownRoutes();
        testWeightedRoutes();
        testRandomizedMaps();
        testRepeatedSearch();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    std::cout << "Dijkstra and A* passed known routes, weighted and zero-cost routes, "
                 "100 seeded random maps, and repeated searches after edits.\n";
    return EXIT_SUCCESS;
}
