#include "core/Grid.hpp"

#include <cstdlib>
#include <iostream>
#include <stdexcept>

namespace {

using pathforge::Grid;
using pathforge::Position;
using pathforge::Terrain;

void require(bool condition, const char* message)
{
    if (!condition) {
        throw std::runtime_error(message);
    }
}

void testEditing()
{
    Grid grid;
    const Position wall{0, 0};
    const Position newStart{3, 4};
    const Position newDestination{3, 6};
    const auto oldStart = grid.start();
    const auto oldDestination = grid.destination();

    require(grid.rows() == 30 && grid.columns() == 40, "Default grid dimensions");
    require(grid.contains(oldStart) && grid.contains(oldDestination) &&
            !(oldStart == oldDestination), "Default endpoints");
    require(grid.at(wall).terrain == Terrain::Empty, "Initial terrain");
    require(grid.setTerrain(wall, Terrain::Wall), "Paint a wall");
    require(grid.at(wall).terrain == Terrain::Wall, "Wall persisted");
    require(!grid.setTerrain(oldStart, Terrain::Wall) &&
            !grid.setTerrain(oldDestination, Terrain::Wall), "Protect both endpoints");
    require(!grid.setStart(wall) && !grid.setDestination(wall), "Reject walls as endpoints");
    require(!grid.setStart(oldDestination) && !grid.setDestination(oldStart), "Reject overlap");
    require(grid.start() == oldStart && grid.destination() == oldDestination, "Rejected moves leave endpoints intact");
    require(grid.setTerrain(wall, Terrain::Empty) &&
            grid.at(wall).terrain == Terrain::Empty, "Erase a wall");
    require(grid.setStart(newStart) && grid.start() == newStart, "Move start");
    require(grid.setDestination(newDestination) &&
            grid.destination() == newDestination, "Move destination");
    require(grid.setTerrain(oldStart, Terrain::Wall) &&
            grid.setTerrain(oldDestination, Terrain::Wall), "Former endpoints are editable");
    require(!grid.setTerrain(newStart, Terrain::Wall) &&
            !grid.setTerrain(newDestination, Terrain::Wall), "Moved endpoints are protected");
}

void testBounds()
{
    Grid grid(2, 3);
    for (const Position position : {Position{-1, 0}, Position{0, -1},
                                   Position{2, 0}, Position{0, 3}}) {
        require(!grid.contains(position), "Reject out-of-bounds coordinates");
        require(!grid.setTerrain(position, Terrain::Wall) &&
                !grid.setStart(position) && !grid.setDestination(position), "Reject invalid edits");
        try {
            grid.at(position);
            throw std::runtime_error("Invalid cell read should throw");
        } catch (const std::out_of_range&) {
        }
    }

    try {
        const Grid invalid(0, 2);
        throw std::runtime_error("Invalid dimensions should throw");
    } catch (const std::invalid_argument&) {
    }

    const Grid singleCell(1, 1);
    require(singleCell.start() == singleCell.destination(), "Single cell shares endpoints");
    const Grid singleColumn(2, 1);
    require(!(singleColumn.start() == singleColumn.destination()), "Column endpoints are distinct");
    const Grid singleRow(1, 2);
    require(!(singleRow.start() == singleRow.destination()), "Row endpoints are distinct");
}

} // namespace

int main()
{
    try {
        testEditing();
        testBounds();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
