#include "core/SearchPlayback.hpp"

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

void testOrderedPlayback()
{
    const Grid grid(1, 3);
    const AStar algorithm;
    const auto result = algorithm.search(grid, {true});
    const auto withoutHistory = algorithm.search(grid);
    require(withoutHistory.events.empty() && withoutHistory.path == result.path &&
            withoutHistory.totalCost == result.totalCost, "Recording preserves the search result");
    require(result.events.size() == 12, "Three insertions, extractions, finalizations and path cells");
    const std::size_t pathOffset = result.events.size() - result.path.size();
    for (std::size_t index = 0; index < result.path.size(); ++index) {
        const auto& event = result.events[pathOffset + index];
        require(event.type == SearchEventType::Path && event.position == result.path[index],
                "Path events follow route order");
    }

    SearchPlayback playback;
    playback.load(result, grid);
    require(playback.state() == PlaybackState::Playing, "Run starts playing");
    require(!playback.hasNoPath(), "A reachable search has no failure notice");
    require(!playback.completedResult(), "Result waits for playback");
    playback.advance(0.25, 2);
    require(playback.overlayAt(grid.start()) == CellOverlay::None, "Accumulate fractional events");
    playback.advance(0.25, 2);
    require(playback.overlayAt(grid.start()) == CellOverlay::Frontier, "First event adds start");

    playback.setPaused(true);
    playback.advance(10, 200);
    require(!playback.extracted(), "Pause holds the event cursor");
    playback.step();
    require(playback.state() == PlaybackState::Paused && playback.extracted() == grid.start(),
            "Single step highlights the extraction");
    playback.step();
    require(!playback.extracted() && playback.overlayAt(grid.start()) == CellOverlay::Explored &&
            playback.overlayAt({0, 1}) == CellOverlay::None, "One event finalizes the start");

    playback.setPaused(false);
    playback.advance(1, 100);
    const auto* completed = playback.completedResult();
    require(completed && completed->found && completed->pathLength() == 2, "Resume reaches the result");
    for (const Position position : result.path) {
        require(playback.overlayAt(position) == CellOverlay::Path, "Path is painted in the overlay");
        require(grid.at(position).terrain == Terrain::Empty, "Playback preserves terrain");
    }
}

void testClearReloadAndInstant()
{
    Grid grid(1, 3);
    const Dijkstra algorithm;
    SearchPlayback playback;
    playback.load(algorithm.search(grid, {true}), grid);
    playback.step();
    playback.clear();
    playback.step();
    playback.finish();
    require(playback.state() == PlaybackState::Idle && !playback.completedResult() &&
            playback.overlayAt(grid.start()) == CellOverlay::None, "Stop clears only playback");

    require(grid.setTerrain({0, 1}, Terrain::Wall), "Set a wall");
    const auto disconnected = algorithm.search(grid, {true});
    require(!disconnected.found && disconnected.events.size() == 3,
            "Unreachable searches retain frontier, extraction, and explored events");
    playback.load(disconnected, grid);
    require(playback.state() == PlaybackState::Playing && !playback.hasNoPath(),
            "Playback starts without a failure notice");
    playback.step();
    playback.step();
    require(playback.state() == PlaybackState::Paused && !playback.hasNoPath(),
            "Pausing before the last event keeps the failure notice hidden");
    playback.step();
    require(playback.hasNoPath() && playback.completedResult() && !playback.completedResult()->found &&
            playback.overlayAt({0, 1}) == CellOverlay::None &&
            playback.overlayAt(grid.start()) == CellOverlay::Explored, "The final event reveals failure");
    playback.clear();
    require(!playback.hasNoPath(), "Clearing the trace dismisses the failure notice");
    require(grid.at({0, 1}).terrain == Terrain::Wall, "Clear preserves the wall");

    playback.load(disconnected, grid);
    playback.finish();
    require(playback.hasNoPath(), "Finishing instantly also reveals failure");

    const Grid singleCell(1, 1);
    playback.load(algorithm.search(singleCell, {true}), singleCell);
    playback.finish();
    require(!playback.hasNoPath() && playback.completedResult() && playback.completedResult()->found &&
            playback.overlayAt(singleCell.start()) == CellOverlay::Path,
            "New grid receives its own final overlay");

    playback.load(algorithm.search(singleCell), singleCell);
    require(playback.completedResult() && playback.overlayAt(singleCell.start()) == CellOverlay::Path,
            "A result without history still displays its final path");
}

void testComparisonPlayback()
{
    const Grid grid;
    const Dijkstra dijkstra;
    const AStar aStar;
    SearchPlayback left;
    SearchPlayback right;
    left.load(dijkstra.search(grid, {true}), grid);
    right.load(aStar.search(grid, {true}), grid);
    for (int event = 0; event < 3; ++event) {
        left.step();
        right.step();
    }
    require(left.visitedCells() == 1 && right.visitedCells() == 1,
            "Both traces count only finalized cells");
    require(left.state() == PlaybackState::Paused && right.state() == PlaybackState::Paused,
            "Stepping both traces pauses both");

    right.finish();
    require(!left.completedResult() && right.completedResult(),
            "The searches can finish at different times");
    left.finish();
    const auto* leftResult = left.completedResult();
    const auto* rightResult = right.completedResult();
    require(leftResult && rightResult && leftResult->found && rightResult->found &&
            leftResult->totalCost == rightResult->totalCost, "Both algorithms solve the same map");
    require(left.visitedCells() > right.visitedCells(),
            "A* visits fewer cells in the open-grid fixture");
    require(left.overlayAt(grid.start()) == CellOverlay::Path &&
            right.overlayAt(grid.start()) == CellOverlay::Path, "Each trace paints its own path");

    left.clear();
    right.clear();
    require(left.visitedCells() == 0 && right.visitedCells() == 0,
            "Clearing both traces resets their counters");
}

} // namespace

int main()
{
    try {
        testOrderedPlayback();
        testClearReloadAndInstant();
        testComparisonPlayback();
    } catch (const std::exception& error) {
        std::cerr << error.what() << '\n';
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
