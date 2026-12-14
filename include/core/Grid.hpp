#pragma once

#include <cstddef>
#include <vector>

namespace pathforge {

struct Position {
    int row;
    int column;
};

constexpr bool operator==(Position left, Position right)
{
    return left.row == right.row && left.column == right.column;
}

enum class Terrain { Empty, Wall };

struct Cell {
    Terrain terrain = Terrain::Empty;
};

class Grid {
public:
    explicit Grid(int rows = 30, int columns = 40);

    int rows() const { return rows_; }
    int columns() const { return columns_; }
    Position start() const { return start_; }
    Position destination() const { return destination_; }

    bool contains(Position position) const;
    const Cell& at(Position position) const;
    bool setTerrain(Position position, Terrain terrain);
    bool setStart(Position position);
    bool setDestination(Position position);

private:
    std::size_t index(Position position) const;
    bool canPlaceEndpoint(Position position, Position otherEndpoint) const;

    int rows_;
    int columns_;
    std::vector<Cell> cells_;
    Position start_;
    Position destination_;
};

} // namespace pathforge
