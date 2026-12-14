#pragma once

#include "core/Grid.hpp"

#include <cstddef>
#include <cstdint>
#include <vector>

namespace pathforge {

using PathCost = std::int64_t;

enum class SearchEventType { Frontier, Extracted, Explored, Path };

struct SearchEvent {
    SearchEventType type;
    Position position;
};

struct SearchOptions {
    bool recordEvents = false;
};

struct SearchResult {
    bool found = false;
    std::vector<Position> path;
    PathCost totalCost = 0;
    std::vector<SearchEvent> events;

    std::size_t pathLength() const { return path.empty() ? 0 : path.size() - 1; }
};

class Pathfinder {
public:
    virtual ~Pathfinder() = default;
    virtual SearchResult search(const Grid& grid, SearchOptions options = {}) const = 0;
};

class Dijkstra final : public Pathfinder {
public:
    SearchResult search(const Grid& grid, SearchOptions options = {}) const override;
};

class AStar final : public Pathfinder {
public:
    SearchResult search(const Grid& grid, SearchOptions options = {}) const override;
};

} // namespace pathforge
