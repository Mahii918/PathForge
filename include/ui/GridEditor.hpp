#pragma once

#include "core/SearchPlayback.hpp"

#include <raylib.h>

#include <array>
#include <optional>
#include <string>

namespace pathforge {

class GridEditor {
public:
    GridEditor();
    ~GridEditor();

    GridEditor(const GridEditor&) = delete;
    GridEditor& operator=(const GridEditor&) = delete;

    void frame();
    bool mapSetupOpen() const { return mapSetupOpen_; }

private:
    enum class Tool { Wall, Erase, Start, Destination, Terrain };
    enum class MapKind { Empty, RandomWalls, Maze };

    void editingControls(Rectangle panel);
    void editGrid(std::optional<Position> hovered);
    bool paintLine(Position from, Position to, Tool brush);
    void playbackControls(Rectangle panel);
    void drawMapSetup(int width, int height, bool acceptInput);
    void applyMapSetup();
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
    int terrainCost_ = 3;
    bool leftStroke_ = false;
    std::size_t hoveredPane_ = 0;
    std::optional<Position> previousCell_;
    std::optional<Tool> previousBrush_;
    const char* message_ = nullptr;
    bool mapSetupOpen_ = false;
    MapKind mapKind_ = MapKind::Empty;
    std::array<std::string, 3> mapFields_{"30", "40", "42"};
    int mapFieldFocus_ = -1;
    bool replaceMapField_ = false;
    bool draggingDensity_ = false;
    int wallDensity_ = 25;
    const char* mapSetupError_ = nullptr;
};

} // namespace pathforge
