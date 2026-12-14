#include "core/Grid.hpp"

#include <stdexcept>

namespace pathforge {
namespace {

std::size_t checkedCellCount(int rows, int columns)
{
    if (rows <= 0 || columns <= 0) {
        throw std::invalid_argument("Grid dimensions must be positive");
    }

    const auto rowCount = static_cast<std::size_t>(rows);
    const auto columnCount = static_cast<std::size_t>(columns);
    if (rowCount > std::vector<Cell>().max_size() / columnCount) {
        throw std::length_error("Grid dimensions exceed storage capacity");
    }
    return rowCount * columnCount;
}

} // namespace

Grid::Grid(int rows, int columns)
    : rows_(rows),
      columns_(columns),
      cells_(checkedCellCount(rows, columns)),
      start_{rows / 2, columns / 4},
      destination_{rows / 2, columns - 1 - columns / 4}
{
    if (columns == 1) {
        start_.row = 0;
        destination_.row = rows - 1;
    }
}

bool Grid::contains(Position position) const
{
    return position.row >= 0 && position.row < rows_ &&
           position.column >= 0 && position.column < columns_;
}

bool Grid::isPassable(Position position) const
{
    return contains(position) && cells_[index(position)].terrain == Terrain::Empty;
}

const Cell& Grid::at(Position position) const
{
    if (!contains(position)) {
        throw std::out_of_range("Cell position is outside the grid");
    }
    return cells_[index(position)];
}

bool Grid::setTerrain(Position position, Terrain terrain)
{
    if (!contains(position) ||
        (terrain == Terrain::Wall && (position == start_ || position == destination_))) {
        return false;
    }

    cells_[index(position)] = Cell{terrain};
    return true;
}

bool Grid::setMovementCost(Position position, int cost)
{
    if (cost < 0 || !isPassable(position)) {
        return false;
    }
    cells_[index(position)].movementCost = cost;
    return true;
}

bool Grid::setStart(Position position)
{
    if (!(position == start_) && !canPlaceEndpoint(position, destination_)) {
        return false;
    }
    start_ = position;
    return true;
}

bool Grid::setDestination(Position position)
{
    if (!(position == destination_) && !canPlaceEndpoint(position, start_)) {
        return false;
    }
    destination_ = position;
    return true;
}

std::size_t Grid::index(Position position) const
{
    return static_cast<std::size_t>(position.row) * static_cast<std::size_t>(columns_) +
           static_cast<std::size_t>(position.column);
}

bool Grid::canPlaceEndpoint(Position position, Position otherEndpoint) const
{
    return position != otherEndpoint && isPassable(position);
}

} // namespace pathforge
