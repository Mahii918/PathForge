#include "algorithms/Pathfinder.hpp"

#include <algorithm>
#include <array>
#include <cstdlib>
#include <limits>
#include <queue>

namespace pathforge {
namespace {

struct FrontierEntry {
    Position position;
    PathCost distance;
    PathCost priority;
};

struct LowestPriorityFirst {
    bool operator()(const FrontierEntry& left, const FrontierEntry& right) const
    {
        if (left.priority != right.priority) {
            return left.priority > right.priority;
        }
        // Prefer larger g-scores when A* has equal f-scores.
        return left.distance < right.distance;
    }
};

template <typename Heuristic>
SearchResult bestFirstSearch(const Grid& grid, Heuristic estimate, SearchOptions options)
{
    const Position start = grid.start();
    const Position goal = grid.destination();
    SearchResult result;
    const auto record = [&result, options](SearchEventType type, Position position) {
        if (options.recordEvents) {
            result.events.push_back({type, position});
        }
    };
    if (start == goal) {
        result.found = true;
        result.path.push_back(start);
        record(SearchEventType::Frontier, start);
        record(SearchEventType::Extracted, start);
        record(SearchEventType::Explored, start);
        record(SearchEventType::Path, start);
        return result;
    }

    const auto columns = static_cast<std::size_t>(grid.columns());
    const std::size_t cellCount = static_cast<std::size_t>(grid.rows()) * columns;
    const auto indexOf = [columns](Position position) {
        return static_cast<std::size_t>(position.row) * columns +
               static_cast<std::size_t>(position.column);
    };

    constexpr PathCost infinity = std::numeric_limits<PathCost>::max();
    std::vector<PathCost> distances(cellCount, infinity);
    std::vector<Position> parents(cellCount);
    std::vector<bool> finalized(cellCount, false);
    std::priority_queue<FrontierEntry, std::vector<FrontierEntry>, LowestPriorityFirst> frontier;
    distances[indexOf(start)] = 0;
    frontier.push({start, 0, estimate(start)});
    record(SearchEventType::Frontier, start);

    while (!frontier.empty()) {
        const FrontierEntry current = frontier.top();
        frontier.pop();
        record(SearchEventType::Extracted, current.position);
        const std::size_t currentIndex = indexOf(current.position);
        if (finalized[currentIndex] || current.distance != distances[currentIndex]) {
            continue;
        }

        finalized[currentIndex] = true;
        record(SearchEventType::Explored, current.position);
        if (current.position == goal) {
            result.found = true;
            result.totalCost = current.distance;
            for (Position position = goal; position != start; position = parents[indexOf(position)]) {
                result.path.push_back(position);
            }
            result.path.push_back(start);
            std::reverse(result.path.begin(), result.path.end());
            if (options.recordEvents) {
                for (const Position position : result.path) {
                    record(SearchEventType::Path, position);
                }
            }
            return result;
        }

        const auto [row, column] = current.position;
        const std::array<Position, 4> neighbors{{
            {row - 1, column}, {row + 1, column},
            {row, column - 1}, {row, column + 1},
        }};
        for (const Position neighbor : neighbors) {
            if (!grid.isPassable(neighbor)) {
                continue;
            }

            const std::size_t neighborIndex = indexOf(neighbor);
            const int entryCost = grid.at(neighbor).movementCost;
            if (finalized[neighborIndex] || current.distance > infinity - entryCost) {
                continue;
            }
            const PathCost candidate = current.distance + entryCost;
            if (candidate >= distances[neighborIndex]) {
                continue;
            }

            distances[neighborIndex] = candidate;
            parents[neighborIndex] = current.position;
            const PathCost priority = candidate + std::min(estimate(neighbor), infinity - candidate);
            frontier.push({neighbor, candidate, priority});
            record(SearchEventType::Frontier, neighbor);
        }
    }
    return result;
}

int minimumEntryCost(const Grid& grid)
{
    int minimum = grid.at(grid.start()).movementCost;
    for (int row = 0; row < grid.rows() && minimum > 0; ++row) {
        for (int column = 0; column < grid.columns(); ++column) {
            const Cell& cell = grid.at({row, column});
            if (cell.terrain == Terrain::Empty) {
                minimum = std::min(minimum, cell.movementCost);
            }
        }
    }
    return minimum;
}

} // namespace

SearchResult Dijkstra::search(const Grid& grid, SearchOptions options) const
{
    return bestFirstSearch(grid, [](Position) -> PathCost { return 0; }, options);
}

SearchResult AStar::search(const Grid& grid, SearchOptions options) const
{
    const Position goal = grid.destination();
    const PathCost minimumCost = minimumEntryCost(grid);
    const auto manhattan = [goal, minimumCost](Position position) {
        const auto rows = static_cast<PathCost>(std::abs(position.row - goal.row));
        const auto columns = static_cast<PathCost>(std::abs(position.column - goal.column));
        return (rows + columns) * minimumCost;
    };
    return bestFirstSearch(grid, manhattan, options);
}

} // namespace pathforge
