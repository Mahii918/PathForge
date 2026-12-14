#include "ui/GridEditor.hpp"

#include <raylib.h>

#include <algorithm>
#include <array>
#include <cstdlib>

namespace pathforge {
namespace {

constexpr Color background{13, 20, 35, 255};
constexpr Color panel{17, 27, 43, 255};
constexpr Color empty{34, 49, 70, 255};
constexpr Color wall{106, 119, 139, 255};
constexpr Color start{83, 218, 153, 255};
constexpr Color destination{255, 109, 123, 255};
constexpr Color foreground{237, 244, 255, 255};
constexpr Color muted{163, 181, 206, 255};
constexpr Color accent{83, 218, 190, 255};
constexpr Color border{55, 72, 97, 255};

struct ToolButton {
    const char* label;
    const char* hint;
    Color indicator;
    int key;
    float width;
};

constexpr std::array<ToolButton, 4> buttons{{
    {"1  Wall", "Left-click or drag on the grid to add walls.", wall, KEY_ONE, 100},
    {"2  Erase", "Left-click or drag over walls to erase them.", muted, KEY_TWO, 100},
    {"3  Start", "Left-click an empty cell to move the start.", start, KEY_THREE, 100},
    {"4  Destination", "Left-click an empty cell to move the destination.",
     destination, KEY_FOUR, 146},
}};

struct GridLayout {
    Rectangle bounds;
    int cellSize;

    Rectangle cell(Position position) const
    {
        return {
            bounds.x + static_cast<float>(position.column * cellSize),
            bounds.y + static_cast<float>(position.row * cellSize),
            static_cast<float>(cellSize),
            static_cast<float>(cellSize),
        };
    }

    std::optional<Position> hitTest(Vector2 mouse) const
    {
        if (mouse.x < bounds.x || mouse.y < bounds.y ||
            mouse.x >= bounds.x + bounds.width || mouse.y >= bounds.y + bounds.height) {
            return std::nullopt;
        }
        const float size = static_cast<float>(cellSize);
        return Position{static_cast<int>((mouse.y - bounds.y) / size),
                        static_cast<int>((mouse.x - bounds.x) / size)};
    }
};

GridLayout layoutGrid(const Grid& grid, int screenWidth, int screenHeight)
{
    constexpr int top = 114;
    constexpr int bottom = 46;
    const int availableHeight = screenHeight - top - bottom;
    const int cellSize = std::max(1, std::min((screenWidth - 64) / grid.columns(),
                                             availableHeight / grid.rows()));
    const int width = cellSize * grid.columns();
    const int height = cellSize * grid.rows();
    return {{static_cast<float>((screenWidth - width) / 2),
             static_cast<float>(top + (availableHeight - height) / 2),
             static_cast<float>(width), static_cast<float>(height)},
            cellSize};
}

void drawEndpoint(Rectangle cell, const char* label)
{
    const int size = static_cast<int>(cell.width);
    if (size < 10) {
        return;
    }
    const int fontSize = size - 2;
    const int x = static_cast<int>(cell.x) + (size - MeasureText(label, fontSize)) / 2;
    const int y = static_cast<int>(cell.y) + (size - fontSize) / 2;
    DrawText(label, x, y, fontSize, background);
}

void drawGrid(const Grid& grid, GridLayout layout, std::optional<Position> hovered)
{
    const Rectangle bounds = layout.bounds;
    DrawRectangleRounded({bounds.x - 8, bounds.y - 8, bounds.width + 16, bounds.height + 16},
                         0.04F, 8, panel);
    const float gap = layout.cellSize >= 8 ? 1.0F : 0.0F;
    for (int row = 0; row < grid.rows(); ++row) {
        for (int column = 0; column < grid.columns(); ++column) {
            const Position position{row, column};
            const bool isStart = position == grid.start();
            const bool isDestination = position == grid.destination();
            Color color = grid.at(position).terrain == Terrain::Wall ? wall : empty;
            if (isStart) {
                color = start;
            } else if (isDestination) {
                color = destination;
            }

            const Rectangle cell = layout.cell(position);
            const Rectangle fill{cell.x, cell.y, cell.width - gap, cell.height - gap};
            DrawRectangleRec(fill, color);
            if (isStart || isDestination) {
                drawEndpoint(fill, isStart ? "S" : "D");
            }
            if (hovered && *hovered == position) {
                DrawRectangleLinesEx(fill, 1, foreground);
            }
        }
    }
}

} // namespace

void GridEditor::frame()
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    const Vector2 mouse = GetMousePosition();
    const GridLayout layout = layoutGrid(grid_, width, height);
    const auto hovered = layout.hitTest(mouse);
    const bool leftPressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const bool leftDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    const bool rightDown = IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
    const bool rightPressed = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT);
    const bool eraseWithRight = rightPressed || rightDown;

    ClearBackground(background);
    DrawText("PathForge", 24, 18, 28, foreground);
    const char* gridLabel = TextFormat("%d x %d grid", grid_.rows(), grid_.columns());
    DrawText(gridLabel, width - 24 - MeasureText(gridLabel, 16), 25, 16, muted);

    float buttonX = 24;
    for (std::size_t index = 0; index < buttons.size(); ++index) {
        const auto& button = buttons[index];
        const Rectangle area{buttonX, 58, button.width, 34};
        const bool over = CheckCollisionPointRec(mouse, area);
        if ((over && leftPressed) || IsKeyPressed(button.key)) {
            tool_ = static_cast<Tool>(index);
            leftStroke_ = false;
            previousCell_.reset();
            message_ = nullptr;
        }
        buttonX += area.width + 8;
    }

    if (!leftDown) {
        leftStroke_ = false;
    }
    if (leftPressed) {
        leftStroke_ = hovered.has_value() && !eraseWithRight &&
                      (tool_ == Tool::Wall || tool_ == Tool::Erase);
        if (hovered && !eraseWithRight && !leftStroke_) {
            const bool placed = tool_ == Tool::Start ? grid_.setStart(*hovered)
                                                     : grid_.setDestination(*hovered);
            message_ = placed ? nullptr : "Choose an empty cell for the endpoint.";
        }
    }

    if (hovered && (eraseWithRight || leftStroke_)) {
        const Terrain terrain = eraseWithRight || tool_ == Tool::Erase ? Terrain::Empty : Terrain::Wall;
        const Position from = previousTerrain_ == terrain ? previousCell_.value_or(*hovered) : *hovered;
        paintLine(from, *hovered, terrain);
        previousCell_ = hovered;
        previousTerrain_ = terrain;
        message_ = nullptr;
    } else {
        previousCell_.reset();
        previousTerrain_.reset();
    }

    buttonX = 24;
    for (std::size_t index = 0; index < buttons.size(); ++index) {
        const auto& button = buttons[index];
        const Rectangle area{buttonX, 58, button.width, 34};
        const bool active = static_cast<Tool>(index) == tool_;
        const bool over = CheckCollisionPointRec(mouse, area);
        DrawRectangleRounded(area, 0.32F, 8, active || over ? empty : panel);
        DrawRectangleRoundedLinesEx(area, 0.32F, 8, 1, active ? accent : border);
        DrawCircle(static_cast<int>(buttonX) + 13, 75, 4, button.indicator);
        DrawText(button.label, static_cast<int>(buttonX) + 24, 68, 14,
                 active ? foreground : muted);
        buttonX += area.width + 8;
    }

    drawGrid(grid_, layout, hovered);
    const auto& selectedTool = buttons[static_cast<std::size_t>(tool_)];
    DrawText(message_ ? message_ : selectedTool.hint, 24, height - 27, 14, muted);
    constexpr const char* exitLabel = "Esc to close";
    DrawText(exitLabel, width - 24 - MeasureText(exitLabel, 14), height - 27, 14, muted);
}

void GridEditor::paintLine(Position from, Position to, Terrain terrain)
{
    // Fill the cells between mouse samples with Bresenham's line algorithm.
    const int columnDistance = std::abs(to.column - from.column);
    const int rowDistance = -std::abs(to.row - from.row);
    const int columnStep = from.column < to.column ? 1 : -1;
    const int rowStep = from.row < to.row ? 1 : -1;
    int error = columnDistance + rowDistance;
    for (;;) {
        grid_.setTerrain(from, terrain);
        if (from == to) {
            return;
        }
        const int doubledError = 2 * error;
        if (doubledError >= rowDistance) {
            error += rowDistance;
            from.column += columnStep;
        }
        if (doubledError <= columnDistance) {
            error += columnDistance;
            from.row += rowStep;
        }
    }
}

} // namespace pathforge
