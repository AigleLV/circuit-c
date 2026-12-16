#include "raylib.h"

int main(void)
{
    const int largeur = 1280;
    const int hauteur = 720;

    InitWindow(largeur, hauteur, "CIRCUIT");
    SetTargetFPS(60);

    while (!WindowShouldClose())
    {
        BeginDrawing();
            ClearBackground(DARKGREEN);
            DrawText("CIRCUIT", 520, 330, 60, RAYWHITE);
        EndDrawing();
    }

    CloseWindow();
    return 0;
}