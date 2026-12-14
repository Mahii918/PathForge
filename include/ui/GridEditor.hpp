#pragma once

#include "core/SearchPlayback.hpp"

#include <raylib.h>

#include <array>
#include <optional>

namespace pathforge {

class GridEditor {
public:
    GridEditor();
    ~GridEditor();

    GridEditor(const GridEditor&) = delete;
    GridEditor& operator=(const GridEditor&) = delete;

    void frame();

private:
    enum class Tool { Wall, Erase, Start, Destination };

    void editingControls(Rectangle panel);
    void editGrid(std::optional<Position> hovered);
    bool paintLine(Position from, Position to, Terrain terrain);
    void playbackControls(Rectangle panel);
    PlaybackState playbackState() const;
    void clearTraces();
    void startSearch();

    Font font_;
    Grid grid_;
    std::array<SearchPlayback, 2> playbacks_;
    bool comparing_ = false;
    bool useAStar_ = true;
    bool instant_ = false;
    bool draggingSpeed_ = false;
    float speed_ = 90;
    Tool tool_ = Tool::Wall;
    bool leftStroke_ = false;
    std::size_t hoveredPane_ = 0;
    std::optional<Position> previousCell_;
    std::optional<Terrain> previousTerrain_;
    const char* message_ = nullptr;
};

} // namespace pathforge
