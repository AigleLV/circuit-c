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
        printf("Circuit %s : %d points de contrôle -> %d points, longueur %.0f m\n",
               t.name, t.ctrl_count, t.count, t.length);
        TrackPoint d = t.pts[0];
        printf("Départ : pos (%.0f, %.0f)  tangente (%.2f, %.2f)  normale (%.2f, %.2f)\n",
               d.pos.x, d.pos.y, d.tangent.x, d.tangent.y, d.normal.x, d.normal.y);
        track_free(&t);
    }

    mode_play_run();

    CloseWindow();
    return 0;
}
