#pragma once

#include "core/SearchPlayback.hpp"

#include <optional>

namespace pathforge {

class GridEditor {
public:
    void frame();

private:
    enum class Tool { Wall, Erase, Start, Destination };

    bool paintLine(Position from, Position to, Terrain terrain);
    void playbackControls();
    void startSearch();

    Grid grid_;
    SearchPlayback playback_;
    bool useAStar_ = true;
    bool instant_ = false;
    bool draggingSpeed_ = false;
    float speed_ = 90;
    Tool tool_ = Tool::Wall;
    bool leftStroke_ = false;
    std::optional<Position> previousCell_;
    std::optional<Terrain> previousTerrain_;
    const char* message_ = nullptr;
};

} // namespace pathforge
