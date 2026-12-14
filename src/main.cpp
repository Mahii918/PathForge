#include <raylib.h>

namespace {

constexpr int initialWidth = 960;
constexpr int initialHeight = 600;
constexpr int minimumWidth = 400;
constexpr int minimumHeight = 280;
constexpr Color background{13, 20, 35, 255};
constexpr Color foreground{237, 244, 255, 255};
constexpr Color muted{163, 181, 206, 255};
constexpr Color accent{83, 218, 190, 255};

void drawCenteredText(const char* label, int y, int fontSize, Color color)
{
    const int x = (GetScreenWidth() - MeasureText(label, fontSize)) / 2;
    DrawText(label, x, y, fontSize, color);
}

void drawWindow()
{
    const int centerX = GetScreenWidth() / 2;
    const int centerY = GetScreenHeight() / 2;

    BeginDrawing();
    ClearBackground(background);
    DrawRectangle(centerX - 20, centerY - 65, 40, 4, accent);
    drawCenteredText("PathForge", centerY - 41, 44, foreground);
    drawCenteredText("Press Esc to close", centerY + 25, 18, muted);
    EndDrawing();
}

} // namespace

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(initialWidth, initialHeight, "PathForge");
    if (!IsWindowReady()) {
        return 1;
    }

    SetWindowMinSize(minimumWidth, minimumHeight);
    SetTargetFPS(60);

    while (!WindowShouldClose()) {
        drawWindow();
    }

    CloseWindow();
    return 0;
}
