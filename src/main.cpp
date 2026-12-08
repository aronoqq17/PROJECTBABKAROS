#include "Game.hpp"

#include <raylib.h>

int main() {
    SetConfigFlags(FLAG_WINDOW_RESIZABLE | FLAG_MSAA_4X_HINT);
    InitWindow(1280, 720, "Проект Бабка: Дорвались");
    if (!IsWindowReady()) return 1;
    SetTargetFPS(60);

    int exitCode = 0;
    {
        // Game (and its render/audio resources) must be destroyed while the
        // raylib window and graphics context are still alive.
        Game game;
        if (!game.Initialize()) {
            exitCode = 1;
        } else {
            while (!WindowShouldClose() && !game.IsFinished()) {
                game.Update(GetFrameTime());
                game.Render();
            }
        }
    }

    CloseWindow();
    return exitCode;
}
