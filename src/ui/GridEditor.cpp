#include "ui/GridEditor.hpp"

#include <raylib.h>

#include <algorithm>
#include <array>
#include <cstdlib>
#include <string>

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
constexpr Color frontier{121, 182, 247, 255};
constexpr Color explored{33, 122, 132, 255};
constexpr Color extracted{198, 235, 255, 255};
constexpr Color path{250, 207, 94, 255};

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
    constexpr int top = 185;
    constexpr int bottom = 74;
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

void drawGrid(const Grid& grid, const SearchPlayback& playback, GridLayout layout,
              std::optional<Position> hovered)
{
    const Rectangle bounds = layout.bounds;
    DrawRectangleRounded({bounds.x - 8, bounds.y - 8, bounds.width + 16, bounds.height + 16},
                         0.04F, 8, panel);
    const float gap = layout.cellSize >= 8 ? 1.0F : 0.0F;
    const auto current = playback.extracted();
    for (int row = 0; row < grid.rows(); ++row) {
        for (int column = 0; column < grid.columns(); ++column) {
            const Position position{row, column};
            const bool isStart = position == grid.start();
            const bool isDestination = position == grid.destination();
            const bool isWall = grid.at(position).terrain == Terrain::Wall;
            Color color = isWall ? wall : empty;
            if (isStart) {
                color = start;
            } else if (isDestination) {
                color = destination;
            } else if (!isWall) {
                switch (playback.overlayAt(position)) {
                case CellOverlay::None: break;
                case CellOverlay::Frontier: color = frontier; break;
                case CellOverlay::Explored: color = explored; break;
                case CellOverlay::Path: color = path; break;
                }
            }

            const Rectangle cell = layout.cell(position);
            const Rectangle fill{cell.x, cell.y, cell.width - gap, cell.height - gap};
            DrawRectangleRec(fill, color);
            if (isStart || isDestination) {
                drawEndpoint(fill, isStart ? "S" : "D");
            }
            if (current == position) {
                DrawRectangleLinesEx(fill, 2, extracted);
            } else if (hovered == position) {
                DrawRectangleLinesEx(fill, 1, foreground);
            }
        }
    }

    if (playback.hasNoPath()) {
        constexpr const char* label = "No path found";
        constexpr int fontSize = 28;
        const int textWidth = MeasureText(label, fontSize);
        const float width = static_cast<float>(textWidth + 64);
        constexpr float height = 70;
        const Rectangle notice{bounds.x + (bounds.width - width) / 2,
                               bounds.y + (bounds.height - height) / 2,
                               width, height};
        constexpr Color alertText{255, 180, 188, 255};
        DrawRectangleRounded(notice, 0.32F, 12, Color{56, 28, 41, 248});
        DrawRectangleRoundedLinesEx(notice, 0.32F, 12, 1, alertText);
        DrawText(label, static_cast<int>(notice.x) + 32,
                 static_cast<int>(notice.y + (height - fontSize) / 2), fontSize, alertText);
    }
}

void drawLegend(int y)
{
    struct LegendItem {
        const char* label;
        Color color;
        bool outline = false;
    };
    constexpr std::array<LegendItem, 8> items{{
        {"Empty", empty}, {"Wall", wall}, {"Start", start}, {"Destination", destination},
        {"Frontier", frontier}, {"Extracted", extracted, true}, {"Explored", explored}, {"Path", path},
    }};
    int x = 24;
    for (const auto& item : items) {
        if (item.outline) {
            DrawRectangleLines(x, y + 2, 10, 10, item.color);
        } else {
            DrawRectangle(x, y + 2, 10, 10, item.color);
        }
        DrawText(item.label, x + 16, y, 14, muted);
        x += 28 + MeasureText(item.label, 14);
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
            const bool movingStart = tool_ == Tool::Start;
            const Position before = movingStart ? grid_.start() : grid_.destination();
            const bool placed = movingStart ? grid_.setStart(*hovered) : grid_.setDestination(*hovered);
            if (placed && before != *hovered) {
                playback_.clear();
            }
            message_ = placed ? nullptr : "Choose an empty cell for the endpoint.";
        }
    }

    if (hovered && (eraseWithRight || leftStroke_)) {
        const Terrain terrain = eraseWithRight || tool_ == Tool::Erase ? Terrain::Empty : Terrain::Wall;
        const Position from = previousTerrain_ == terrain ? previousCell_.value_or(*hovered) : *hovered;
        if (paintLine(from, *hovered, terrain)) {
            playback_.clear();
        }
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

    playbackControls();
    playback_.advance(GetFrameTime(), speed_);
    drawGrid(grid_, playback_, layout, hovered);
    drawLegend(height - 53);

    const auto& selectedTool = buttons[static_cast<std::size_t>(tool_)];
    std::string status = message_ ? message_ : selectedTool.hint;
    if (!message_) {
        if (const auto* result = playback_.completedResult()) {
            status = result->found ? "Path found  |  " + std::to_string(result->pathLength()) +
                                         " moves  |  Cost " + std::to_string(result->totalCost)
                                   : "Edit the walls or move an endpoint, then restart.";
        } else if (playback_.state() == PlaybackState::Playing) {
            status = "Playing search";
        } else if (playback_.state() == PlaybackState::Paused) {
            status = "Paused";
        }
    }
    DrawText(status.c_str(), 24, height - 27, 14, muted);
    constexpr const char* exitLabel = "Esc to close";
    DrawText(exitLabel, width - 24 - MeasureText(exitLabel, 14), height - 27, 14, muted);
}

void GridEditor::playbackControls()
{
    const Vector2 mouse = GetMousePosition();
    const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const auto state = playback_.state();
    const bool active = state == PlaybackState::Playing || state == PlaybackState::Paused;
    const bool paused = state == PlaybackState::Paused;

    const auto button = [mouse, clicked](Rectangle area, const char* label, bool enabled,
                                         bool highlighted = false) {
        const bool over = CheckCollisionPointRec(mouse, area);
        DrawRectangleRounded(area, 0.30F, 8, enabled && (highlighted || over) ? empty : panel);
        DrawRectangleRoundedLinesEx(area, 0.30F, 8, 1, highlighted ? accent : border);
        const int x = static_cast<int>(area.x + (area.width - static_cast<float>(MeasureText(label, 14))) / 2);
        DrawText(label, x, static_cast<int>(area.y) + 8, 14, enabled ? foreground : muted);
        return enabled && over && clicked;
    };

    constexpr float row = 102;
    constexpr float height = 30;
    const bool chooseAlgorithm = button({24, row, 120, height}, useAStar_ ? "Algo: A*" : "Algo: Dijkstra", true);
    const bool startClicked = button({152, row, 70, height}, "Start", !active, !active);
    const bool pauseClicked = button({230, row, 84, height}, paused ? "Resume" : "Pause", active);
    const bool stepClicked = button({322, row, 66, height}, "Step", active);
    const bool restartClicked = button({396, row, 84, height}, "Restart", true);
    const bool stopClicked = button({488, row, 96, height},
                                    state == PlaybackState::Finished ? "Clear trace" : "Stop",
                                    state != PlaybackState::Idle);
    const bool instantClicked = button({400, 143, 120, height}, instant_ ? "Instant: On" : "Instant: Off",
                                       true, instant_);

    constexpr Rectangle track{133, 155, 240, 5};
    constexpr Rectangle sliderHit{125, 144, 256, 27};
    constexpr float slowest = 15;
    constexpr float fastest = 1800;
    if (clicked && CheckCollisionPointRec(mouse, sliderHit)) {
        draggingSpeed_ = true;
    }
    if (draggingSpeed_) {
        const float fraction = std::clamp((mouse.x - track.x) / track.width, 0.0F, 1.0F);
        speed_ = slowest + fraction * (fastest - slowest);
        draggingSpeed_ = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    }
    const float fillWidth = track.width * (speed_ - slowest) / (fastest - slowest);
    DrawText(TextFormat("%d events/s", static_cast<int>(speed_)), 24, 150, 14, muted);
    DrawRectangleRounded(track, 1, 8, border);
    DrawRectangleRounded({track.x, track.y, fillWidth, track.height}, 1, 8, accent);
    DrawCircleV({track.x + fillWidth, track.y + track.height / 2}, 6, accent);

    if (instantClicked) {
        instant_ = !instant_;
        if (instant_) {
            playback_.finish();
        }
    }
    if (chooseAlgorithm) {
        useAStar_ = !useAStar_;
        playback_.clear();
        message_ = nullptr;
    }

    const bool space = IsKeyPressed(KEY_SPACE);
    if (stopClicked || IsKeyPressed(KEY_C)) {
        playback_.clear();
        message_ = "Trace cleared.";
    } else if (startClicked || restartClicked || IsKeyPressed(KEY_R) || (space && !active)) {
        startSearch();
    } else if (pauseClicked || (space && active)) {
        playback_.setPaused(!paused);
    } else if (stepClicked || IsKeyPressed(KEY_N)) {
        playback_.step();
    }
}

void GridEditor::startSearch()
{
    const Dijkstra dijkstra;
    const AStar aStar;
    const Pathfinder& algorithm = useAStar_ ? static_cast<const Pathfinder&>(aStar)
                                           : static_cast<const Pathfinder&>(dijkstra);
    playback_.load(algorithm.search(grid_, {true}), grid_);
    if (instant_) {
        playback_.finish();
    }
    message_ = nullptr;
}

bool GridEditor::paintLine(Position from, Position to, Terrain terrain)
{
    // Fill the cells between mouse samples with Bresenham's line algorithm.
    const int columnDistance = std::abs(to.column - from.column);
    const int rowDistance = -std::abs(to.row - from.row);
    const int columnStep = from.column < to.column ? 1 : -1;
    const int rowStep = from.row < to.row ? 1 : -1;
    int error = columnDistance + rowDistance;
    bool changed = false;
    for (;;) {
        const Cell& cell = grid_.at(from);
        if ((cell.terrain != terrain || cell.movementCost != 1) && grid_.setTerrain(from, terrain)) {
            changed = true;
        }
        if (from == to) {
            return changed;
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
