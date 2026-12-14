#pragma once

#include "algorithms/Pathfinder.hpp"

#include <optional>

namespace pathforge {

enum class CellOverlay { None, Frontier, Explored, Path };
enum class PlaybackState { Idle, Playing, Paused, Finished };

class SearchPlayback {
public:
    void load(SearchResult result, const Grid& grid);
    void clear();
    void setPaused(bool paused);
    void step();
    void finish();
    void advance(double seconds, double eventsPerSecond);

    PlaybackState state() const { return state_; }
    std::size_t visitedCells() const { return visitedCells_; }
    bool hasNoPath() const;
    std::optional<Position> extracted() const { return extracted_; }
    CellOverlay overlayAt(Position position) const;
    const SearchResult* completedResult() const;

private:
    void applyNext();
    std::size_t index(Position position) const;

    std::optional<SearchResult> result_;
    std::vector<CellOverlay> overlay_;
    std::optional<Position> extracted_;
    PlaybackState state_ = PlaybackState::Idle;
    std::size_t columns_ = 0;
    std::size_t nextEvent_ = 0;
    std::size_t visitedCells_ = 0;
    double eventCredit_ = 0;
};

} // namespace pathforge
