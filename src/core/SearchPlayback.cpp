#include "core/SearchPlayback.hpp"

#include <utility>

namespace pathforge {

void SearchPlayback::load(SearchResult result, const Grid& grid)
{
    clear();
    columns_ = static_cast<std::size_t>(grid.columns());
    overlay_.assign(static_cast<std::size_t>(grid.rows()) * columns_, CellOverlay::None);
    result_ = std::move(result);
    state_ = PlaybackState::Playing;
    if (result_->events.empty()) {
        for (const Position position : result_->path) {
            overlay_[index(position)] = CellOverlay::Path;
        }
        state_ = PlaybackState::Finished;
    }
}

void SearchPlayback::clear()
{
    state_ = PlaybackState::Idle;
    result_.reset();
    overlay_.clear();
    extracted_.reset();
    nextEvent_ = 0;
    visitedCells_ = 0;
    eventCredit_ = 0;
}

void SearchPlayback::setPaused(bool paused)
{
    if (state_ == PlaybackState::Playing || state_ == PlaybackState::Paused) {
        state_ = paused ? PlaybackState::Paused : PlaybackState::Playing;
        eventCredit_ = 0;
    }
}

void SearchPlayback::step()
{
    setPaused(true);
    if (state_ == PlaybackState::Paused) {
        applyNext();
    }
}

void SearchPlayback::finish()
{
    while (state_ == PlaybackState::Playing || state_ == PlaybackState::Paused) {
        applyNext();
    }
}

void SearchPlayback::advance(double seconds, double eventsPerSecond)
{
    if (state_ != PlaybackState::Playing) {
        return;
    }
    eventCredit_ += seconds * eventsPerSecond;
    while (eventCredit_ >= 1 && state_ == PlaybackState::Playing) {
        eventCredit_ -= 1;
        applyNext();
    }
}

CellOverlay SearchPlayback::overlayAt(Position position) const
{
    return state_ == PlaybackState::Idle ? CellOverlay::None : overlay_[index(position)];
}

const SearchResult* SearchPlayback::completedResult() const
{
    return state_ == PlaybackState::Finished ? &*result_ : nullptr;
}

bool SearchPlayback::hasNoPath() const
{
    const SearchResult* result = completedResult();
    return result && !result->found;
}

void SearchPlayback::applyNext()
{
    const SearchEvent& event = result_->events[nextEvent_++];
    extracted_.reset();
    switch (event.type) {
    case SearchEventType::Frontier:
        overlay_[index(event.position)] = CellOverlay::Frontier;
        break;
    case SearchEventType::Extracted:
        extracted_ = event.position;
        break;
    case SearchEventType::Explored:
        overlay_[index(event.position)] = CellOverlay::Explored;
        ++visitedCells_;
        break;
    case SearchEventType::Path:
        overlay_[index(event.position)] = CellOverlay::Path;
        break;
    }
    if (nextEvent_ == result_->events.size()) {
        extracted_.reset();
        state_ = PlaybackState::Finished;
    }
}

std::size_t SearchPlayback::index(Position position) const
{
    return static_cast<std::size_t>(position.row) * columns_ +
           static_cast<std::size_t>(position.column);
}

} // namespace pathforge
