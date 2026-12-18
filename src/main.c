#include "raylib.h"
#include "mode_play.h"
#include <stdio.h>
#include "track.h"

int main(void)
{
    InitWindow(1280, 720, "CIRCUIT");
    SetTargetFPS(60);

    Track t;
    if (track_load(&t, "circuits/ovale.txt")) {
        printf("Circuit %s : largeur %.0f m, %d points\n", t.name, t.width, t.ctrl_count);
        track_free(&t);
    }

    mode_play_run();

    CloseWindow();
    return 0;
}
