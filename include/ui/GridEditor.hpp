#pragma once

#include "core/Grid.hpp"

#include <optional>

namespace pathforge {

class GridEditor {
public:
    void frame();

private:
    enum class Tool { Wall, Erase, Start, Destination };

    void paintLine(Position from, Position to, Terrain terrain);

    Grid grid_;
    Tool tool_ = Tool::Wall;
    bool leftStroke_ = false;
    std::optional<Position> previousCell_;
    std::optional<Terrain> previousTerrain_;
    const char* message_ = nullptr;
};

} // namespace pathforge
