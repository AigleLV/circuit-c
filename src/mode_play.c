#include "raylib.h"
#include "mode_play.h"
#include "car.h"
#include "render.h"
#include "skid.h"

#define DT (1.0f / 120.0f)   // pas de temps de la physique : 120 fois par seconde

static CarInput read_keyboard(void)
{
    CarInput in = { 0 };   // tout à zéro

    if (IsKeyDown(KEY_UP))    in.throttle = 1.0f;
    if (IsKeyDown(KEY_DOWN))  in.brake    = 1.0f;
    if (IsKeyDown(KEY_LEFT))  in.steer   -= 1.0f;
    if (IsKeyDown(KEY_RIGHT)) in.steer   += 1.0f;
    in.handbrake = IsKeyDown(KEY_SPACE);

    return in;
}

void mode_play_run(void)
{
    Car car;
    car_init(&car, (Vec2){ 64.0f, 36.0f }, 0.0f);   // centre de l'écran, vers la droite
    
    static Skids skids;          // static : en dehors de la pile
    skids_init(&skids);

    float accumulator = 0.0f;

    bool show_hud = true;

    bool debug = false;

    while (!WindowShouldClose())
    {
        // 1. Entrées
        CarInput input = read_keyboard();

        if (IsKeyPressed(KEY_TAB)) show_hud = (!show_hud);
        if (IsKeyPressed(KEY_A)) debug = (!debug);

        // 2. Physique, toujours par pas de DT
        accumulator += GetFrameTime();
        if (accumulator > 0.25f) accumulator = 0.25f;
        while (accumulator >= DT) {
            car_update(&car, input, DT);
            accumulator -= DT;
        }
        skids_update(&skids, &car);

        // 3. Dessin
        BeginDrawing();
            ClearBackground(DARKGREEN);
            render_skids(&skids);          // au sol : avant la voiture
            render_car(&car);
            if (debug) render_car_debug(&car);
            if (show_hud) {
                render_hud(&car, input);
                render_telemetry(&car);
            }
        EndDrawing();
    }
}
