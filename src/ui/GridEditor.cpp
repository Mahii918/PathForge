#include "ui/GridEditor.hpp"
#include "core/MapGenerator.hpp"

#ifdef _WIN32
#define WIN32_LEAN_AND_MEAN
#define NOMINMAX
#define NOGDI
#define NOUSER
#include <windows.h>
#endif

#include <algorithm>
#include <array>
#include <charconv>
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
constexpr Color terrainThree{199, 122, 75, 255};
constexpr Color terrainFive{162, 91, 55, 255};
constexpr Color terrainTen{121, 63, 44, 255};

Color terrainColor(int cost)
{
    if (cost >= 10) {
        return terrainTen;
    }
    return cost >= 5 ? terrainFive : terrainThree;
}

bool readMapNumber(const std::string& text, std::uint32_t& value)
{
    const char* end = text.data() + text.size();
    const auto result = std::from_chars(text.data(), end, value);
    return result.ec == std::errc{} && result.ptr == end;
}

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

constexpr std::array<ToolButton, 5> buttons{{
    {"Wall", "Click or drag to add walls.", wall, KEY_ONE},
    {"Erase", "Click or drag over walls to remove them.", muted, KEY_TWO},
    {"Start", "Click an empty square to move the start.", start, KEY_THREE},
    {"Goal", "Click an empty square to move the goal.", destination, KEY_FOUR},
    {"Terrain", "Choose a cost, then paint it on open squares.", terrainThree, KEY_FIVE},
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
                   ButtonStyle style = ButtonStyle::Normal, bool acceptInput = true)
{
    const bool hovered = enabled && acceptInput && CheckCollisionPointRec(GetMousePosition(), area);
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

constexpr int comparisonHeader = 36;
constexpr int comparisonFooter = 31;
constexpr int comparisonGridPadding = 10;

GridLayout layoutGrid(const Grid& grid, Rectangle board, int top, int bottom, int horizontalPadding)
{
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

std::array<Rectangle, 2> comparisonPanes(const Grid& grid, Rectangle board)
{
    constexpr float padding = 8;
    constexpr float gap = 8;
    const float x = board.x + padding;
    const float y = board.y + padding;
    const float width = board.width - 2 * padding;
    const float height = board.height - (board.width >= 620 ? 46 : 64);
    if (board.width >= 570) {
        const float paneWidth = (width - gap) / 2;
        const int cellSize = (static_cast<int>(paneWidth) - comparisonGridPadding) / grid.columns();
        const float fittedHeight = static_cast<float>(cellSize * grid.rows() +
                                                      comparisonHeader + comparisonFooter);
        const float paneHeight = std::min(height, fittedHeight);
        const float centeredY = y + (height - paneHeight) / 2;
        return {{{x, centeredY, paneWidth, paneHeight},
                 {x + paneWidth + gap, centeredY, paneWidth, paneHeight}}};
    }

    const float paneHeight = (height - gap) / 2;
    return {{{x, y, width, paneHeight}, {x, y + paneHeight + gap, width, paneHeight}}};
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
    const float gap = layout.cellSize >= 4 ? 1.0F : 0.0F;
    const auto current = playback.extracted();
    for (int row = 0; row < grid.rows(); ++row) {
        for (int column = 0; column < grid.columns(); ++column) {
            const Position position{row, column};
            const bool isStart = position == grid.start();
            const bool isDestination = position == grid.destination();
            const Cell& model = grid.at(position);
            const bool isWall = model.terrain == Terrain::Wall;
            const bool weighted = !isWall && model.movementCost != 1;
            const auto overlay = playback.overlayAt(position);
            Color color = isWall ? wall : (weighted ? terrainColor(model.movementCost) : empty);
            if (isStart) {
                color = start;
            } else if (isDestination) {
                color = destination;
            } else if (!isWall) {
                switch (overlay) {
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
            if (weighted) {
                if (isStart || isDestination || overlay != CellOverlay::None) {
                    const float marker = std::min(4.0F, fill.width / 3);
                    DrawRectangleRec({fill.x + fill.width - marker, fill.y, marker, marker}, terrainThree);
                } else if (layout.cellSize >= 14) {
                    const char* cost = TextFormat("%d", model.movementCost);
                    constexpr int fontSize = 12;
                    drawText(font, cost, fill.x + (fill.width - textWidth(font, cost, fontSize)) / 2,
                             fill.y + (fill.height - fontSize) / 2, fontSize, foreground);
                }
            }
            if (current == position) {
                DrawRectangleLinesEx(fill, layout.cellSize >= 8 ? 2.0F : 1.0F, extracted);
            } else if (hovered == position) {
                DrawRectangleLinesEx(fill, 1, foreground);
            }
        }
    }

    if (playback.hasNoPath()) {
        constexpr const char* label = "No path found";
        const bool small = bounds.width < 240;
        const int fontSize = small ? 20 : 30;
        const float padding = small ? 14.0F : 30.0F;
        const float width = textWidth(font, label, fontSize) + 2 * padding;
        const float height = small ? 44.0F : 64.0F;
        const Rectangle notice{bounds.x + (bounds.width - width) / 2,
                               bounds.y + (bounds.height - height) / 2,
                               width, height};
        constexpr Color alertText{255, 180, 188, 255};
        DrawRectangleRounded(notice, 0.32F, 12, Color{56, 28, 41, 248});
        DrawRectangleRoundedLinesEx(notice, 0.32F, 12, 1, alertText);
        drawText(font, label, notice.x + padding,
                 notice.y + (height - static_cast<float>(fontSize)) / 2, fontSize, alertText);
    }
}

void drawComparisonPane(const Font& font, Rectangle pane, const char* algorithm, const Grid& grid,
                        const SearchPlayback& playback, GridLayout layout, std::optional<Position> hovered)
{
    drawPanel(pane, background);
    drawText(font, algorithm, pane.x + 12, pane.y + 8, 19, foreground);
    if (playback.state() != PlaybackState::Idle) {
        const std::string visited = "Visited " + std::to_string(playback.visitedCells());
        drawText(font, visited.c_str(),
                 pane.x + pane.width - 12 - textWidth(font, visited.c_str(), 15),
                 pane.y + 10, 15, muted);
    }
    drawGrid(font, grid, playback, layout, hovered);

    if (const auto* result = playback.completedResult(); result && result->found) {
        const std::string route = std::to_string(result->pathLength()) + " moves  |  Cost " +
                                  std::to_string(result->totalCost);
        drawText(font, route.c_str(), pane.x + 12, pane.y + pane.height - 25, 15, start);
    }
}

void drawLegend(const Font& font, Rectangle board)
{
    struct LegendItem {
        const char* label;
        Color color;
        bool outline = false;
    };
    constexpr std::array<LegendItem, 9> items{{
        {"Empty", empty}, {"Wall", wall}, {"Start", start}, {"Goal", destination}, {"Cost", terrainThree},
        {"Queued", frontier}, {"Current", extracted, true}, {"Visited", explored}, {"Path", path},
    }};
    const std::size_t columns = board.width >= 620 ? items.size() : 5;
    const int fontSize = board.width < 310 ? 15 : 17;
    const float top = board.y + board.height - (columns == items.size() ? 27 : 45);
    for (std::size_t first = 0; first < items.size(); first += columns) {
        const float y = top + static_cast<float>(first / columns) * 21;
        float x = board.x + 12;
        for (std::size_t index = first; index < std::min(first + columns, items.size()); ++index) {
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
    const bool setupWasOpen = mapSetupOpen_;

    ClearBackground(background);
    drawText(font_, "PathForge", 17, 9, 36, foreground);
    const float tabsRight = static_cast<float>(width) - 14;
    const bool singleClicked = controlButton(font_, {tabsRight - 210, 12, 101, 30}, "Single view",
                                             true, comparing_ ? ButtonStyle::Normal : ButtonStyle::Selected,
                                             !mapSetupOpen_);
    const bool compareClicked = controlButton(font_, {tabsRight - 101, 12, 101, 30}, "Compare",
                                              true, comparing_ ? ButtonStyle::Selected : ButtonStyle::Normal,
                                              !mapSetupOpen_);
    if ((singleClicked && comparing_) || (compareClicked && !comparing_)) {
        comparing_ = compareClicked;
        clearTraces();
        leftStroke_ = false;
        previousCell_.reset();
        message_ = nullptr;
    }
    drawDivider(14, 53, static_cast<float>(width - 28));

    const auto panes = comparing_ ? comparisonPanes(grid_, workspace.board)
                                  : std::array<Rectangle, 2>{workspace.board, {}};
    std::array<GridLayout, 2> layouts{};
    const std::size_t paneCount = comparing_ ? 2 : 1;
    std::optional<Position> hovered;
    for (std::size_t index = 0; index < paneCount; ++index) {
        const int bottom = comparing_ ? comparisonFooter : (workspace.board.width >= 620 ? 47 : 62);
        layouts[index] = layoutGrid(grid_, panes[index], comparing_ ? comparisonHeader : 45,
                                    bottom, comparing_ ? comparisonGridPadding : 22);
        if (const auto cell = layouts[index].hitTest(GetMousePosition())) {
            if (hoveredPane_ != index) {
                previousCell_.reset();
            }
            hoveredPane_ = index;
            hovered = cell;
        }
    }

    drawPanel(workspace.editing, panel);
    drawPanel(workspace.board, canvas);
    drawPanel(workspace.search, panel);
    editingControls(workspace.editing);
    if (!mapSetupOpen_) {
        editGrid(hovered);
    }
    playbackControls(workspace.search);
    if (!mapSetupOpen_) {
        const double elapsed = GetFrameTime();
        for (auto& playback : playbacks_) {
            playback.advance(elapsed, speed_);
        }
    }

    if (comparing_) {
        drawComparisonPane(font_, panes[0], "Dijkstra", grid_, playbacks_[0], layouts[0], hovered);
        drawComparisonPane(font_, panes[1], "A*", grid_, playbacks_[1], layouts[1], hovered);
    } else {
        drawText(font_, "Grid", workspace.board.x + 12, workspace.board.y + 9, 22, foreground);
        drawGrid(font_, grid_, playbacks_[0], layouts[0], hovered);
    }
    drawLegend(font_, workspace.board);

    const auto& selectedTool = buttons[static_cast<std::size_t>(tool_)];
    std::string status = message_ ? message_ : selectedTool.hint;
    Color statusColor = muted;
    if (!message_) {
        const auto state = playbackState();
        if (state == PlaybackState::Finished) {
            const auto* result = playbacks_[0].completedResult();
            if (result && !result->found) {
                status = "Edit the walls or move an endpoint, then restart.";
            } else if (comparing_) {
                status = "Comparison complete";
                statusColor = start;
            } else if (result) {
                status = "Path found  |  " + std::to_string(result->pathLength()) +
                         " moves  |  Cost " + std::to_string(result->totalCost);
                statusColor = start;
            }
        } else if (state == PlaybackState::Playing) {
            status = comparing_ ? "Showing both searches" : "Showing search progress";
        } else if (state == PlaybackState::Paused) {
            status = "Paused";
        }
    }
    const float statusY = static_cast<float>(height) - 31;
    drawText(font_, status.c_str(), 17, statusY, 18, statusColor);
    constexpr const char* exitLabel = "Esc to close";
    drawText(font_, exitLabel, static_cast<float>(width) - 17 - textWidth(font_, exitLabel, 16),
             statusY, 16, muted);
    if (mapSetupOpen_) {
        drawMapSetup(width, height, setupWasOpen);
    }
}

void GridEditor::editingControls(Rectangle area)
{
    const float x = area.x + 10;
    const float innerWidth = area.width - 20;
    const Vector2 mouse = GetMousePosition();
    const bool leftPressed = !mapSetupOpen_ && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    drawText(font_, "Map tools", x + 2, area.y + 9, 22, foreground);
    for (std::size_t index = 0; index < buttons.size(); ++index) {
        const auto& button = buttons[index];
        const auto tool = static_cast<Tool>(index);
        const Rectangle row{x, area.y + 45 + static_cast<float>(index) * 43, innerWidth, 37};
        const bool over = !mapSetupOpen_ && CheckCollisionPointRec(mouse, row);
        if ((over && leftPressed) || (!mapSetupOpen_ && IsKeyPressed(button.key))) {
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
    if (tool_ == Tool::Terrain) {
        constexpr std::array<int, 3> costs{3, 5, 10};
        constexpr float gap = 5;
        const float width = (innerWidth - 2 * gap) / 3;
        for (std::size_t index = 0; index < costs.size(); ++index) {
            const int cost = costs[index];
            const Rectangle option{x + static_cast<float>(index) * (width + gap),
                                   area.y + 260, width, 31};
            if (controlButton(font_, option, TextFormat("%d", cost), true,
                              terrainCost_ == cost ? ButtonStyle::Selected : ButtonStyle::Normal,
                              !mapSetupOpen_)) {
                terrainCost_ = cost;
                previousCell_.reset();
            }
        }
    }
    drawDivider(x + 2, area.y + 304, innerWidth - 4);
    drawText(font_, "Right-drag to erase", x + 2, area.y + 315, 15, muted);
    if (controlButton(font_, {x, area.y + 344, innerWidth, 35}, "Map setup", true,
                      ButtonStyle::Normal, !mapSetupOpen_)) {
        mapFields_[0] = std::to_string(grid_.rows());
        mapFields_[1] = std::to_string(grid_.columns());
        mapSetupOpen_ = true;
        mapFieldFocus_ = -1;
        draggingDensity_ = false;
        mapSetupError_ = nullptr;
        leftStroke_ = false;
        previousCell_.reset();
    }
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
                      (tool_ == Tool::Wall || tool_ == Tool::Erase || tool_ == Tool::Terrain);
        if (hovered && !eraseWithRight && !leftStroke_) {
            const bool movingStart = tool_ == Tool::Start;
            const Position before = movingStart ? grid_.start() : grid_.destination();
            const bool placed = movingStart ? grid_.setStart(*hovered) : grid_.setDestination(*hovered);
            if (placed && before != *hovered) {
                clearTraces();
            }
            message_ = placed ? nullptr : "Choose an empty square.";
        }
    }

    if (hovered && (eraseWithRight || leftStroke_)) {
        const Tool brush = eraseWithRight ? Tool::Erase : tool_;
        const Position from = previousBrush_ == brush ? previousCell_.value_or(*hovered) : *hovered;
        if (paintLine(from, *hovered, brush)) {
            clearTraces();
        }
        previousCell_ = hovered;
        previousBrush_ = brush;
        message_ = nullptr;
    } else {
        previousCell_.reset();
        previousBrush_.reset();
    }
}

void GridEditor::playbackControls(Rectangle area)
{
    const Vector2 mouse = GetMousePosition();
    const bool clicked = !mapSetupOpen_ && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);
    const float x = area.x + 12;
    const float y = comparing_ ? area.y - 92 : area.y;
    const float width = area.width - 24;
    constexpr float gap = 7;
    const float half = (width - gap) / 2;
    const float second = x + half + gap;
    const auto button = [this](Rectangle bounds, const char* label, bool enabled = true,
                               ButtonStyle style = ButtonStyle::Normal) {
        return controlButton(font_, bounds, label, enabled, style, !mapSetupOpen_);
    };
    if (!comparing_) {
        drawText(font_, "Algorithm", x, y + 9, 22, foreground);
        const bool aStarClicked = button({x, y + 45, half, 32}, "A*", true,
                                         useAStar_ ? ButtonStyle::Selected : ButtonStyle::Normal);
        const bool dijkstraClicked = button({second, y + 45, half, 32}, "Dijkstra", true,
                                            useAStar_ ? ButtonStyle::Normal : ButtonStyle::Selected);
        if ((aStarClicked && !useAStar_) || (dijkstraClicked && useAStar_)) {
            useAStar_ = aStarClicked;
            clearTraces();
            message_ = nullptr;
        }
        drawDivider(x, y + 91, width);
    }

    drawText(font_, "Playback", x, y + 101, 22, foreground);

    const auto state = playbackState();
    const bool active = state == PlaybackState::Playing || state == PlaybackState::Paused;
    const bool paused = state == PlaybackState::Paused;
    const bool startClicked = button({x, y + 135, width, 36}, comparing_ ? "Run both" : "Start search",
                                     !active, ButtonStyle::Primary);
    const bool pauseClicked = button({x, y + 179, half, 32}, paused ? "Resume" : "Pause", active);
    const bool stepClicked = button({second, y + 179, half, 32}, "Step", active);
    const bool restartClicked = button({x, y + 219, half, 32}, "Restart");
    const bool stopClicked = button({second, y + 219, half, 32},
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
    if (draggingSpeed_ && !mapSetupOpen_) {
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

    const bool instantClicked = button({x, y + 338, width, 32},
                                       instant_ ? "Instant result: On" : "Instant result: Off",
                                       true, instant_ ? ButtonStyle::Selected : ButtonStyle::Normal);
    if (mapSetupOpen_) {
        return;
    }
    if (instantClicked) {
        instant_ = !instant_;
        if (instant_) {
            for (auto& playback : playbacks_) {
                playback.finish();
            }
        }
    }
    const bool space = IsKeyPressed(KEY_SPACE);
    if (stopClicked || IsKeyPressed(KEY_C)) {
        clearTraces();
        message_ = "Search highlights cleared.";
    } else if (startClicked || restartClicked || IsKeyPressed(KEY_R) || (space && !active)) {
        startSearch();
    } else if (pauseClicked || (space && active)) {
        for (auto& playback : playbacks_) {
            playback.setPaused(!paused);
        }
    } else if (stepClicked || IsKeyPressed(KEY_N)) {
        for (auto& playback : playbacks_) {
            playback.step();
        }
    }
}

void GridEditor::drawMapSetup(int width, int height, bool acceptInput)
{
    DrawRectangle(0, 0, width, height, Color{5, 9, 14, 175});
    constexpr float dialogWidth = 468;
    constexpr float dialogHeight = 382;
    const Rectangle area{(static_cast<float>(width) - dialogWidth) / 2,
                         (static_cast<float>(height) - dialogHeight) / 2, dialogWidth, dialogHeight};
    drawPanel(area, panel);
    const float x = area.x + 18;
    const float y = area.y;
    const float innerWidth = area.width - 36;
    constexpr float gap = 8;
    const float columnWidth = (innerWidth - 2 * gap) / 3;
    const Vector2 mouse = GetMousePosition();
    const bool clicked = acceptInput && IsMouseButtonPressed(MOUSE_BUTTON_LEFT);

    drawText(font_, "Map setup", x, y + 14, 25, foreground);
    constexpr std::array<const char*, 3> kinds{"Empty", "Random walls", "Maze"};
    for (std::size_t index = 0; index < kinds.size(); ++index) {
        const auto kind = static_cast<MapKind>(index);
        const Rectangle option{x + static_cast<float>(index) * (columnWidth + gap),
                               y + 58, columnWidth, 36};
        if (controlButton(font_, option, kinds[index], true,
                          mapKind_ == kind ? ButtonStyle::Selected : ButtonStyle::Normal,
                          acceptInput)) {
            mapKind_ = kind;
            mapFieldFocus_ = -1;
            mapSetupError_ = nullptr;
        }
    }

    const int fieldCount = mapKind_ == MapKind::Empty ? 2 : 3;
    constexpr std::array<const char*, 3> labels{"Rows", "Columns", "Seed"};
    for (int index = 0; index < fieldCount; ++index) {
        const float fieldX = x + static_cast<float>(index) * (columnWidth + gap);
        const Rectangle input{fieldX, y + 137, columnWidth, 36};
        if (clicked && CheckCollisionPointRec(mouse, input)) {
            mapFieldFocus_ = index;
            replaceMapField_ = true;
        }
        const bool focused = mapFieldFocus_ == index;
        drawText(font_, labels[static_cast<std::size_t>(index)], fieldX, y + 110, 17, foreground);
        DrawRectangleRounded(input, 0.2F, 8, focused && replaceMapField_ ? empty : background);
        DrawRectangleRoundedLinesEx(input, 0.2F, 8, 1, focused ? accent : border);
        drawText(font_, mapFields_[static_cast<std::size_t>(index)].c_str(),
                 fieldX + 10, input.y + 8, 18, foreground);
    }

    if (acceptInput && IsKeyPressed(KEY_TAB)) {
        mapFieldFocus_ = (mapFieldFocus_ + 1) % fieldCount;
        replaceMapField_ = true;
    }
    if (acceptInput && mapFieldFocus_ >= 0) {
        auto& field = mapFields_[static_cast<std::size_t>(mapFieldFocus_)];
        if (IsKeyPressed(KEY_BACKSPACE)) {
            if (replaceMapField_) {
                field.clear();
            } else if (!field.empty()) {
                field.pop_back();
            }
            replaceMapField_ = false;
            mapSetupError_ = nullptr;
        }
        for (int character = GetCharPressed(); character > 0; character = GetCharPressed()) {
            if (character < '0' || character > '9') {
                continue;
            }
            if (replaceMapField_) {
                field.clear();
                replaceMapField_ = false;
            }
            if (field.size() < (mapFieldFocus_ == 2 ? 10U : 2U)) {
                field.push_back(static_cast<char>(character));
                mapSetupError_ = nullptr;
            }
        }
    }

    if (mapKind_ == MapKind::RandomWalls) {
        drawText(font_, "Wall density", x, y + 195, 18, foreground);
        const Rectangle track{x + 6, y + 233, innerWidth - 12, 5};
        const Rectangle hit{x, y + 223, innerWidth, 26};
        if (clicked && CheckCollisionPointRec(mouse, hit)) {
            draggingDensity_ = true;
            mapFieldFocus_ = -1;
        }
        if (draggingDensity_) {
            const float fraction = std::clamp((mouse.x - track.x) / track.width, 0.0F, 1.0F);
            wallDensity_ = static_cast<int>(std::round(fraction * 100));
            draggingDensity_ = IsMouseButtonDown(MOUSE_BUTTON_LEFT);
        }
        const char* percent = TextFormat("%d%%", wallDensity_);
        drawText(font_, percent, x + innerWidth - textWidth(font_, percent, 17), y + 196, 17, foreground);
        const float fill = track.width * static_cast<float>(wallDensity_) / 100;
        DrawRectangleRec(track, border);
        DrawRectangleRec({track.x, track.y, fill, track.height}, accent);
        DrawCircleV({track.x + fill, track.y + track.height / 2}, 6, accent);
    }

    const char* hint = mapKind_ == MapKind::Empty ? "Rows 8-60, columns 8-80."
                                                : "Use the same settings and seed to recreate a map.";
    drawText(font_, mapSetupError_ ? mapSetupError_ : hint, x, y + 278,
             16, mapSetupError_ ? destination : muted);
    const bool cancel = controlButton(font_, {x + innerWidth - 220, y + 326, 98, 37}, "Cancel",
                                      true, ButtonStyle::Normal, acceptInput);
    const bool apply = controlButton(font_, {x + innerWidth - 114, y + 326, 114, 37}, "Replace map",
                                     true, ButtonStyle::Primary, acceptInput);
    if (cancel || (acceptInput && IsKeyPressed(KEY_ESCAPE))) {
        mapSetupOpen_ = false;
    } else if (apply || (acceptInput && IsKeyPressed(KEY_ENTER))) {
        applyMapSetup();
    }
}

void GridEditor::applyMapSetup()
{
    std::uint32_t rows = 0;
    std::uint32_t columns = 0;
    std::uint32_t seed = 0;
    if (!readMapNumber(mapFields_[0], rows) || !readMapNumber(mapFields_[1], columns) ||
        rows < 8 || rows > 60 || columns < 8 || columns > 80) {
        mapSetupError_ = "Enter 8-60 rows and 8-80 columns.";
        return;
    }
    if (mapKind_ != MapKind::Empty && !readMapNumber(mapFields_[2], seed)) {
        mapSetupError_ = "Enter a whole-number seed from 0 to 4294967295.";
        return;
    }

    const int rowCount = static_cast<int>(rows);
    const int columnCount = static_cast<int>(columns);
    switch (mapKind_) {
    case MapKind::Empty:
        grid_ = Grid(rowCount, columnCount);
        message_ = "Empty map ready.";
        break;
    case MapKind::RandomWalls:
        grid_ = generateRandomWalls(rowCount, columnCount, wallDensity_, seed);
        message_ = AStar{}.search(grid_).found ? "Random map ready."
                                               : "This map has no route. Erase walls or change the seed.";
        break;
    case MapKind::Maze:
        grid_ = generateMaze(rowCount, columnCount, seed);
        message_ = "Maze ready.";
        break;
    }
    clearTraces();
    previousCell_.reset();
    previousBrush_.reset();
    mapSetupOpen_ = false;
}

PlaybackState GridEditor::playbackState() const
{
    const auto secondary = playbacks_[1].state();
    if (secondary == PlaybackState::Playing || secondary == PlaybackState::Paused) {
        return secondary;
    }
    return playbacks_[0].state();
}

void GridEditor::clearTraces()
{
    for (auto& playback : playbacks_) {
        playback.clear();
    }
}

void GridEditor::startSearch()
{
    const Dijkstra dijkstra;
    const AStar aStar;
    const Pathfinder& first = !comparing_ && useAStar_ ? static_cast<const Pathfinder&>(aStar)
                                                       : static_cast<const Pathfinder&>(dijkstra);
    playbacks_[0].load(first.search(grid_, {true}), grid_);
    if (comparing_) {
        playbacks_[1].load(aStar.search(grid_, {true}), grid_);
    }
    if (instant_) {
        for (auto& playback : playbacks_) {
            playback.finish();
        }
    }
    message_ = nullptr;
}

bool GridEditor::paintLine(Position from, Position to, Tool brush)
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
        if (brush == Tool::Terrain) {
            if (cell.movementCost != terrainCost_ && grid_.setMovementCost(from, terrainCost_)) {
                changed = true;
            }
        } else {
            const Terrain terrain = brush == Tool::Wall ? Terrain::Wall : Terrain::Empty;
            if ((cell.terrain != terrain || cell.movementCost != 1) && grid_.setTerrain(from, terrain)) {
                changed = true;
            }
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
