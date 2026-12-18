#include "raylib.h"
#include "mode_play.h"

int main(int argc, char **argv)
{

    const char *circuit;
    if (argc < 2) {
        circuit = "circuits/virages.txt";
    } else {
        circuit = argv[1];
    }

    InitWindow(1280, 720, "CIRCUIT");
    SetTargetFPS(60);

    mode_play_run(circuit);

    CloseWindow();
    return 0;
}