#include "raylib.h"
#include "mode_play.h"

int main(void)
{
    InitWindow(1280, 720, "CIRCUIT");
    SetTargetFPS(60);

    mode_play_run("circuits/ovale.txt");

    CloseWindow();
    return 0;
}