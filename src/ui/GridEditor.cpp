#include "ui/GridEditor.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#define NOUSER
#include <windows.h>
#endif

#include <algorithm>
#include <array>
#include <cmath>
#include <cstdlib>
#include <string>

namespace pathforge {
namespace {

constexpr Color background{15, 21, 30, 255};
constexpr Color panel{24, 32, 44, 255};
constexpr Color canvas{18, 25, 35, 255};
constexpr Color empty{40, 53, 71, 255};
constexpr Color wall{108, 122, 142, 255};
constexpr Color start{83, 218, 153, 255};
constexpr Color destination{255, 109, 123, 255};
constexpr Color foreground{248, 251, 255, 255};
constexpr Color muted{194, 207, 225, 255};
constexpr Color disabled{139, 155, 176, 255};
constexpr Color accent{83, 218, 190, 255};
constexpr Color border{48, 61, 79, 255};
constexpr Color frontier{121, 182, 247, 255};
constexpr Color explored{33, 122, 132, 255};
constexpr Color extracted{198, 235, 255, 255};
constexpr Color path{250, 207, 94, 255};

Font loadUiFont()
{
#ifdef _WIN32
    std::array<char, MAX_PATH> windowsDirectory{};
    const auto length = GetWindowsDirectoryA(windowsDirectory.data(),
                                             static_cast<UINT>(windowsDirectory.size()));
    if (length > 0 && length < windowsDirectory.size()) {
        const std::string fonts = std::string(windowsDirectory.data()) + "/Fonts/";
        const std::string semibold = fonts + "seguisb.ttf";
        const std::string fontPath = FileExists(semibold.c_str()) ? semibold : fonts + "segoeui.ttf";
        if (FileExists(fontPath.c_str())) {
            const Font font = LoadFontEx(fontPath.c_str(), 40, nullptr, 0);
            if (IsFontValid(font)) {
                SetTextureFilter(font.texture, TEXTURE_FILTER_BILINEAR);
                return font;
            }
        }
    }
#endif
    return GetFontDefault();
}

constexpr float textSpacing = 0.25F;

float textWidth(const Font& font, const char* label, int size)
{
    return MeasureTextEx(font, label, static_cast<float>(size), textSpacing).x;
}

void drawText(const Font& font, const char* label, float x, float y, int size, Color color)
{
    DrawTextEx(font, label, {std::round(x), std::round(y)}, static_cast<float>(size), textSpacing, color);
}

struct ToolButton {
    const char* label;
    const char* hint;
    Color indicator;
    int key;
};

constexpr std::array<ToolButton, 4> buttons{{
    {"Wall", "Click or drag to add walls.", wall, KEY_ONE},
    {"Erase", "Click or drag over walls to remove them.", muted, KEY_TWO},
    {"Start", "Click an empty square to move the start.", start, KEY_THREE},
    {"Goal", "Click an empty square to move the goal.", destination, KEY_FOUR},
}};

struct WorkspaceLayout {
    Rectangle editing;
    Rectangle board;
    Rectangle search;
};

WorkspaceLayout layoutWorkspace(int screenWidth, int screenHeight)
{
    constexpr float margin = 14;
    constexpr float gutter = 12;
    constexpr float top = 68;
    const float width = static_cast<float>(screenWidth);
    const float height = static_cast<float>(screenHeight) - top - 44;
    const float editingWidth = std::clamp(width * 0.14F, 144.0F, 180.0F);
    const float searchWidth = std::clamp(width * 0.18F, 172.0F, 232.0F);
    const float searchX = width - margin - searchWidth;
    const float boardX = margin + editingWidth + gutter;
    return {{margin, top, editingWidth, height},
            {boardX, top, searchX - gutter - boardX, height},
            {searchX, top, searchWidth, height}};
}

void drawPanel(Rectangle area, Color fill)
{
    DrawRectangleRounded(area, 0.025F, 8, fill);
    DrawRectangleRoundedLinesEx(area, 0.025F, 8, 1, border);
}

void drawDivider(float x, float y, float width)
{
    DrawRectangleRec({x, y, width, 1}, border);
}

enum class ButtonStyle { Normal, Selected, Primary };

bool controlButton(const Font& font, Rectangle area, const char* label, bool enabled = true,
                   ButtonStyle style = ButtonStyle::Normal)
{
    const bool hovered = enabled && CheckCollisionPointRec(GetMousePosition(), area);
    Color fill = hovered ? empty : background;
    Color outline = border;
    Color text = enabled ? foreground : disabled;
    if (style == ButtonStyle::Primary && enabled) {
        fill = hovered ? Color{130, 236, 214, 255} : accent;
        outline = fill;
        text = background;
    } else if (style == ButtonStyle::Selected) {
        fill = empty;
        outline = accent;
    }
    DrawRectangleRounded(area, 0.22F, 8, fill);
    DrawRectangleRoundedLinesEx(area, 0.22F, 8, 1, outline);
    constexpr int fontSize = 18;
    const float labelWidth = textWidth(font, label, fontSize);
    drawText(font, label, area.x + (area.width - labelWidth) / 2,
             area.y + (area.height - fontSize) / 2, fontSize, text);
    return hovered && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
}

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

GridLayout layoutGrid(const Grid& grid, Rectangle board)
{
    constexpr int horizontalPadding = 22;
    constexpr int top = 45;
    const int bottom = board.width >= 620 ? 47 : 62;
    const int availableWidth = static_cast<int>(board.width) - horizontalPadding;
    const int availableHeight = static_cast<int>(board.height) - top - bottom;
    const int cellSize = std::max(1, std::min(availableWidth / grid.columns(),
                                             availableHeight / grid.rows()));
    const int width = cellSize * grid.columns();
    const int height = cellSize * grid.rows();
    return {{board.x + static_cast<float>((static_cast<int>(board.width) - width) / 2),
             board.y + static_cast<float>(top + (availableHeight - height) / 2),
             static_cast<float>(width), static_cast<float>(height)},
            cellSize};
}

void drawEndpoint(const Font& font, Rectangle cell, const char* label)
{
    const int size = static_cast<int>(cell.width);
    if (size < 10) {
        return;
    }
    const int fontSize = size - 2;
    const float x = cell.x + (cell.width - textWidth(font, label, fontSize)) / 2;
    const float y = cell.y + (cell.height - static_cast<float>(fontSize)) / 2;
    drawText(font, label, x, y, fontSize, background);
}

void drawGrid(const Font& font, const Grid& grid, const SearchPlayback& playback, GridLayout layout,
              std::optional<Position> hovered)
{
    const Rectangle bounds = layout.bounds;
    DrawRectangleLinesEx({bounds.x - 1, bounds.y - 1, bounds.width + 2, bounds.height + 2},
                         1, border);
    constexpr float gap = 1;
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
                drawEndpoint(font, fill, isStart ? "S" : "D");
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
        const int fontSize = bounds.width < 300 ? 26 : 32;
        const float width = textWidth(font, label, fontSize) + 64;
        constexpr float height = 70;
        const Rectangle notice{bounds.x + (bounds.width - width) / 2,
                               bounds.y + (bounds.height - height) / 2,
                               width, height};
        constexpr Color alertText{255, 180, 188, 255};
        DrawRectangleRounded(notice, 0.32F, 12, Color{56, 28, 41, 248});
        DrawRectangleRoundedLinesEx(notice, 0.32F, 12, 1, alertText);
        drawText(font, label, notice.x + 32,
                 notice.y + (height - static_cast<float>(fontSize)) / 2, fontSize, alertText);
    }
}

void drawLegend(const Font& font, Rectangle board)
{
    struct LegendItem {
        const char* label;
        Color color;
        bool outline = false;
    };
    constexpr std::array<LegendItem, 8> items{{
        {"Empty", empty}, {"Wall", wall}, {"Start", start}, {"Goal", destination},
        {"Queued", frontier}, {"Current", extracted, true}, {"Visited", explored}, {"Path", path},
    }};
    const std::size_t columns = board.width >= 620 ? 8 : 4;
    const int fontSize = board.width < 310 ? 15 : 17;
    const float top = board.y + board.height - (columns == 8 ? 27 : 45);
    for (std::size_t first = 0; first < items.size(); first += columns) {
        const float y = top + static_cast<float>(first / columns) * 21;
        float x = board.x + 12;
        for (std::size_t index = first; index < first + columns; ++index) {
            const auto& item = items[index];
            const Rectangle swatch{x, y + 5, 9, 9};
            if (item.outline) {
                DrawRectangleLinesEx(swatch, 1, item.color);
            } else {
                DrawRectangleRec(swatch, item.color);
            }
            drawText(font, item.label, x + 13, y, fontSize, foreground);
            x += 13 + textWidth(font, item.label, fontSize) + 9;
        }
    }
}

} // namespace

GridEditor::GridEditor() : font_(loadUiFont())
{
}

GridEditor::~GridEditor()
{
    if (font_.texture.id != GetFontDefault().texture.id) {
        UnloadFont(font_);
    }
}

void GridEditor::frame()
{
    const int width = GetScreenWidth();
    const int height = GetScreenHeight();
    const WorkspaceLayout workspace = layoutWorkspace(width, height);
    const GridLayout gridLayout = layoutGrid(grid_, workspace.board);
    const auto hovered = gridLayout.hitTest(GetMousePosition());

    ClearBackground(background);
    drawText(font_, "PathForge", 17, 9, 36, foreground);
    drawDivider(14, 53, static_cast<float>(width - 28));

    drawPanel(workspace.editing, panel);
    drawPanel(workspace.board, canvas);
    drawPanel(workspace.search, panel);
    editingControls(workspace.editing);
    editGrid(hovered);
    playbackControls(workspace.search);
    playback_.advance(GetFrameTime(), speed_);

    const float boardLeft = workspace.board.x;
    const float boardTop = workspace.board.y;
    drawText(font_, "Grid", boardLeft + 12, boardTop + 9, 22, foreground);
    drawGrid(font_, grid_, playback_, gridLayout, hovered);
    drawLegend(font_, workspace.board);

    const auto& selectedTool = buttons[static_cast<std::size_t>(tool_)];
    std::string status = message_ ? message_ : selectedTool.hint;
    Color statusColor = muted;
    if (!message_) {
        if (const auto* result = playback_.completedResult()) {
            if (result->found) {
                status = "Path found  |  " + std::to_string(result->pathLength()) +
                         " moves  |  Cost " + std::to_string(result->totalCost);
                statusColor = start;
            } else {
                status = "Edit the walls or move an endpoint, then restart.";
            }
        } else if (playback_.state() == PlaybackState::Playing) {
            status = "Showing search progress";
        } else if (playback_.state() == PlaybackState::Paused) {
            status = "Paused";
        }
    }
    const float statusY = static_cast<float>(height) - 31;
    drawText(font_, status.c_str(), 17, statusY, 18, statusColor);
    constexpr const char* exitLabel = "Esc to close";
    drawText(font_, exitLabel, static_cast<float>(width) - 17 - textWidth(font_, exitLabel, 16),
             statusY, 16, muted);
}

void GridEditor::editingControls(Rectangle area)
{
    const float x = area.x + 10;
    const float innerWidth = area.width - 20;
    const Vector2 mouse = GetMousePosition();
    const bool leftPressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    drawText(font_, "Map tools", x + 2, area.y + 9, 22, foreground);
    for (std::size_t index = 0; index < buttons.size(); ++index) {
        const auto& button = buttons[index];
        const auto tool = static_cast<Tool>(index);
        const Rectangle row{x, area.y + 45 + static_cast<float>(index) * 43, innerWidth, 37};
        const bool over = CheckCollisionPointRec(mouse, row);
        if ((over && leftPressed) || IsKeyPressed(button.key)) {
            tool_ = tool;
            leftStroke_ = false;
            previousCell_.reset();
            message_ = nullptr;
        }

        const bool active = tool_ == tool;
        DrawRectangleRounded(row, 0.19F, 8, active || over ? empty : panel);
        if (active) {
            DrawRectangleRec({row.x + 1, row.y + 7, 2, row.height - 14}, accent);
        }
        DrawRectangleRec({row.x + 10, row.y + 14, 9, 9}, button.indicator);
        drawText(font_, button.label, row.x + 25, row.y + 8, 19, foreground);
        const Rectangle shortcut{row.x + row.width - 25, row.y + 9, 19, 19};
        DrawRectangleRounded(shortcut, 0.24F, 6, background);
        const char* key = TextFormat("%d", static_cast<int>(index) + 1);
        drawText(font_, key, shortcut.x + (shortcut.width - textWidth(font_, key, 15)) / 2,
                 shortcut.y, 15, muted);
    }
    drawDivider(x + 2, area.y + 225, innerWidth - 4);
    drawText(font_, "Right-drag to erase", x + 2, area.y + 237, 15, muted);
}

void GridEditor::editGrid(std::optional<Position> hovered)
{
    const bool leftPressed = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const bool leftDown = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
    const bool eraseWithRight = IsMouseButtonPressed(MOUSE_BUTTON_RIGHT) ||
                                IsMouseButtonDown(MOUSE_BUTTON_RIGHT);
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
            message_ = placed ? nullptr : "Choose an empty square.";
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

}

void GridEditor::playbackControls(Rectangle area)
{
    const Vector2 mouse = GetMousePosition();
    const bool clicked = IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const float x = area.x + 12;
    const float y = area.y;
    const float width = area.width - 24;
    constexpr float gap = 7;
    const float half = (width - gap) / 2;
    const float second = x + half + gap;
    drawText(font_, "Algorithm", x, y + 9, 22, foreground);
    const bool aStarClicked = controlButton(font_, {x, y + 45, half, 32}, "A*", true,
                                            useAStar_ ? ButtonStyle::Selected : ButtonStyle::Normal);
    const bool dijkstraClicked = controlButton(font_, {second, y + 45, half, 32}, "Dijkstra", true,
                                               useAStar_ ? ButtonStyle::Normal : ButtonStyle::Selected);
    if ((aStarClicked && !useAStar_) || (dijkstraClicked && useAStar_)) {
        useAStar_ = aStarClicked;
        playback_.clear();
        message_ = nullptr;
    }

    drawDivider(x, y + 91, width);
    drawText(font_, "Playback", x, y + 101, 22, foreground);

    const auto state = playback_.state();
    const bool active = state == PlaybackState::Playing || state == PlaybackState::Paused;
    const bool paused = state == PlaybackState::Paused;
    const bool startClicked = controlButton(font_, {x, y + 135, width, 36}, "Start search", !active,
                                           ButtonStyle::Primary);
    const bool pauseClicked = controlButton(font_, {x, y + 179, half, 32}, paused ? "Resume" : "Pause", active);
    const bool stepClicked = controlButton(font_, {second, y + 179, half, 32}, "Step", active);
    const bool restartClicked = controlButton(font_, {x, y + 219, half, 32}, "Restart");
    const bool stopClicked = controlButton(font_, {second, y + 219, half, 32},
                                           state == PlaybackState::Finished ? "Clear" : "Stop",
                                           state != PlaybackState::Idle);

    drawDivider(x, y + 266, width);
    const Rectangle track{x + 6, y + 310, width - 12, 4};
    const Rectangle sliderHit{x, y + 300, width, 24};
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
    drawText(font_, "Speed", x, y + 277, 18, foreground);
    const char* rate = TextFormat("%d events/s", static_cast<int>(speed_));
    drawText(font_, rate, x + width - textWidth(font_, rate, 15), y + 279, 15, muted);
    DrawRectangleRounded(track, 1, 8, border);
    DrawRectangleRounded({track.x, track.y, fillWidth, track.height}, 1, 8, accent);
    DrawCircleV({track.x + fillWidth, track.y + track.height / 2}, 6, accent);

    const bool instantClicked = controlButton(font_, {x, y + 338, width, 32},
                                              instant_ ? "Instant result: On" : "Instant result: Off",
                                              true, instant_ ? ButtonStyle::Selected : ButtonStyle::Normal);
    if (instantClicked) {
        instant_ = !instant_;
        if (instant_) {
            playback_.finish();
        }
    }
    const bool space = IsKeyPressed(KEY_SPACE);
    if (stopClicked || IsKeyPressed(KEY_C)) {
        playback_.clear();
        message_ = "Search highlights cleared.";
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
