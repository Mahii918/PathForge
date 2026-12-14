#include "ui/GridEditor.hpp"

#include <raylib.h>

int main()
{
    SetConfigFlags(FLAG_WINDOW_RESIZABLE);
    InitWindow(1200, 800, "PathForge");
    if (!IsWindowReady()) {
        return 1;
    }

    SetWindowMinSize(640, 520);
    SetTargetFPS(60);
    {
        pathforge::GridEditor editor;
        while (!WindowShouldClose()) {
            BeginDrawing();
            editor.frame();
            EndDrawing();
        }
    }

    CloseWindow();
    return 0;
}
