#include "core.h"

int main() {
    InitWindow(1280, 720, "cmp?");

    Start();

    while (!WindowShouldClose()) {
        Update();
        
        BeginDrawing();
        Draw();
        EndDrawing();
    }

    End();
    CloseWindow();
}
