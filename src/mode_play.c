#include <math.h>      // atan2f
#include <stdio.h>     // printf
#include "raylib.h"

#include "mode_play.h"
#include "car.h"
#include "render.h"
#include "skid.h"
#include "track.h"
#include "terrain.h"
#include "race.h"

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

// Place la voiture 8 m derrière la ligne de départ, dans le sens de la piste
static void place_on_grid(Car *car, const Track *t)
{
    const TrackPoint *depart = &t->pts[0];
    Vec2  pos = vec2_sub(depart->pos, vec2_scale(depart->tangent, 8.0f));   // 8 m en arrière
    float cap = atan2f(depart->tangent.y, depart->tangent.x);              // l'angle de la tangente
    car_init(car, pos, cap);
}

void mode_play_run(const char *circuit)
{
    Track track;
    if (!track_load(&track, circuit)) return;    // le message d'erreur est déjà affiché
    printf("Circuit %s : %.0f m\n", track.name, track.length);

    Terrain terrain;
    if (!terrain_build(&terrain, &track)) {
        fprintf(stderr, "Erreur : plus de mémoire pour le terrain\n");
        track_free(&track);
        return;
    }
    printf("Terrain : %d x %d cases\n", terrain.w, terrain.h);
    render_terrain_init(&terrain, &track);       // le décor, dessiné une seule fois

    Car car;
    place_on_grid(&car, &track);
    Race race;
    race_init(&race, &track, &car);
    printf("%d checkpoints\n", race.cp_count);
    float zoom = 1.0f;

    static Skids skids;          // static : en dehors de la pile
    skids_init(&skids);

    float accumulator = 0.0f;
    bool  show_hud    = true;
    bool  debug       = false;

    while (!WindowShouldClose())
    {
        // 1. Entrées
        CarInput input = read_keyboard();

        if (IsKeyPressed(KEY_TAB)) show_hud = !show_hud;
        if (IsKeyPressed(KEY_A))   debug    = !debug;        // A en QWERTY = touche Q en AZERTY
        if (IsKeyPressed(KEY_R)) {                           // R : retour sur la ligne de départ
            place_on_grid(&car, &track);
            skids_init(&skids);                              // effacer les traces de pneus
            race_init(&race, &track, &car);                  // chrono remis à zéro            
        }
        zoom *= 1.0f + 0.1f * GetMouseWheelMove();           // molette : +10 % par cran
        if (zoom < 0.2f) zoom = 0.2f;                        // garder zoom entre 0.2 et 3
        if (zoom > 3.0f) zoom = 3.0f;

        // 2. Physique, toujours par pas de DT
        accumulator += GetFrameTime();
        if (accumulator > 0.25f) accumulator = 0.25f;
        while (accumulator >= DT) {
            terrain_sense(&terrain, &car);       // le sol sous les roues, juste avant la physique
            car_update(&car, input, DT);
            terrain_collide(&terrain, &car);     // les murs, juste après la physique  
            if (race_update(&race, &track, &terrain, &car, DT)) {   // un tour vient de finir
                char dernier[16], meilleur[16];
                format_time(race.last_lap, dernier, sizeof dernier);
                format_time(race.best_lap, meilleur, sizeof meilleur);
                printf("Tour %d : %s%s   meilleur : %s\n", race.laps, dernier,
                       race.last_valid ? "" : " (invalide)", race.best_lap > 0.0f ? meilleur : "aucun");
            }
            accumulator -= DT;
        }
        skids_update(&skids, &car);

        // 3. Dessin
        BeginDrawing();
            ClearBackground(DARKGREEN);            // l'herbe
            render_begin_world(&car, zoom);        // ce qui suit bouge avec la caméra
                render_terrain();                  // herbe, sable, vibreurs, piste, murs : une seule image
                render_skids(&skids);              // au sol : avant la voiture
                render_car(&car);
                if (debug) {
                    render_track_debug(&track);
                    render_car_debug(&car);
                    render_race_debug(&track, &race);
                }
            render_end_world();                    // ce qui suit reste fixe à l'écran
            render_race_hud(&race);                // le chrono : toujours affiché
            
            if (show_hud) {
                render_hud(&car, input);
                render_telemetry(&car);
            }
        EndDrawing();
    }

    render_terrain_free();
    terrain_free(&terrain);
    track_free(&track);
}





