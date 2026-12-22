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
#include "records.h"

#define DT (1.0f / 120.0f)   // pas de temps de la physique : 120 fois par seconde

// ============================================================
//  OUTILS
// ============================================================

// Lit le clavier : gaz, frein, volant et frein à main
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

// Le fichier du fantôme de ce circuit avec cette voiture : "fantomes/Ovale_GT.txt"
static void ghost_path(const Play *p, char *buf, int size)
{
    snprintf(buf, size, "%s/%s_%s.txt", GHOST_DIR, p->track.name, p->car.params.name);
}

// ============================================================
//  LA COURSE
// ============================================================

// Charge le circuit (NULL = parking) et la voiture, puis place tout au départ. false si erreur
bool play_start(Play *p, const char *circuit, const char *voiture)
{
    p->libre = (circuit == NULL);                           // pas de circuit : le parking
    if (p->libre) {
        p->track = (Track){ 0 };                            // un circuit vide : aucun point
        if (!terrain_build_parking(&p->terrain, PARKING_W, PARKING_H)) {
            fprintf(stderr, "Erreur : plus de mémoire pour le parking\n");
            return false;
        }
        render_terrain_init(&p->terrain, NULL);             // NULL : dessine un parking
    } 
    else {
        if (!track_load(&p->track, circuit)) return false;      // le message d'erreur est déjà affiché
        if (!terrain_build(&p->terrain, &p->track)) {
            fprintf(stderr, "Erreur : plus de mémoire pour le terrain\n");
            track_free(&p->track);           // ce qui a déjà réussi doit être libéré
            return false;
        }
        render_terrain_init(&p->terrain, &p->track);            // le décor, dessiné une seule fois
        printf("Circuit %s : %.0f m\n", p->track.name, p->track.length);
    }
    
    p->voiture  = voiture;
    p->zoom     = 1.0f;
    p->show_hud = p->libre;     // affiché d'office au parking, TAB sinon
    p->debug    = false;
    play_restart(p);
    if (!p->libre) {
        char path[128];
        ghost_path(p, path, sizeof path);        // APRÈS play_restart, qui lit le nom de la voiture
        ghost_load(&p->ghost, path);
    }
    return true;
}

// Recommence : voiture sur la grille, chrono et traces à zéro
void play_restart(Play *p)
{
    if (p->libre) car_init(&p->car, (Vec2){ 0.0f, 0.0f }, 0.0f);   // au milieu du parking, cap 0
    else          place_on_grid(&p->car, &p->track);
    car_params_load(&p->car.params, p->voiture);   // APRÈS car_init, qui remet les valeurs par défaut
    if (!p->libre) race_init(&p->race, &p->track, &p->car);
    skids_init(&p->skids);
    p->accumulator = 0.0f;
    p->new_record  = false;
}

// Calcule une image de jeu : clavier, physique, chrono, fantôme. true quand la course est finie
bool play_update(Play *p, Records *rs)
{
    // 1. Entrées
    p->input = read_keyboard();
    if (IsKeyPressed(KEY_TAB)) p->show_hud = !p->show_hud;
    if (IsKeyPressed(KEY_A))   p->debug    = !p->debug;     // A en QWERTY = touche Q en AZERTY
    if (IsKeyPressed(KEY_R))   play_restart(p);             // R : on recommence la course
    p->zoom *= 1.0f + 0.1f * GetMouseWheelMove();           // molette : +10 % par cran
    if (p->zoom < 0.2f) p->zoom = 0.2f;
    if (p->zoom > 3.0f) p->zoom = 3.0f;

    // 2. Physique, toujours par pas de DT
    bool fini = false;
    p->accumulator += GetFrameTime();
    if (p->accumulator > 0.25f) p->accumulator = 0.25f;
    while (p->accumulator >= DT && !fini) {
        terrain_sense(&p->terrain, &p->car);
        car_update(&p->car, p->input, DT);
        terrain_collide(&p->terrain, &p->car);
        if (!p->libre && race_update(&p->race, &p->track, &p->terrain, &p->car, DT)) {   // un tour vient de finir
            if (p->race.last_valid && records_update(rs, p->track.name, p->car.params.name, p->race.last_lap)) {
                p->new_record = true;
                records_save(rs, RECORDS_FILE);              // tout de suite : rien n'est perdu
            }
            if (p->race.last_valid && (p->ghost.time == 0.0f || p->race.last_lap < p->ghost.time)) {   // 1er tour valide, ou meilleur
                p->trace.time = p->race.last_lap;
                p->ghost      = p->trace;            // copie tout le tour d'un coup
                char path[128];
                ghost_path(p, path, sizeof path);
                MakeDirectory(GHOST_DIR);            // raylib : crée le dossier s'il n'existe pas
                ghost_save(&p->ghost, path);
            }
            if (p->race.laps == PLAY_LAPS) fini = true;      // c'était le dernier tour
        }
        if (!p->libre) ghost_record(&p->trace, p->race.lap_time, &p->car);   // APRÈS race_update
        p->accumulator -= DT;
    }
    skids_update(&p->skids, &p->car);
    return fini;
}

// Dessine une image de jeu : le sol, le fantôme, la voiture, puis les panneaux
void play_draw(const Play *p)
{
    ClearBackground(DARKGREEN);                  // l'herbe
    render_begin_world(&p->car, p->zoom);        // ce qui suit bouge avec la caméra
        render_terrain();
        render_skids(&p->skids);
        Vec2  pos;
        float cap;
        if (!p->libre && p->race.started && ghost_at(&p->ghost, p->race.lap_time, &pos, &cap)) {
            Car fantome     = p->car;                // la même voiture…
            fantome.pos     = pos;                   // … à la place du fantôme
            fantome.heading = cap;
            render_ghost(&fantome);
        }

        render_car(&p->car);
        if (p->debug) {
            render_car_debug(&p->car);
            if (!p->libre) {
                render_track_debug(&p->track);
                render_race_debug(&p->track, &p->race);
            }
        }
    render_end_world();                          // ce qui suit reste fixe à l'écran
    if (!p->libre) render_race_hud(&p->race);
    if (p->show_hud) {
        render_hud(&p->car, p->input);
        render_telemetry(&p->car);
    }
}

// Rend la mémoire du circuit
void play_free(Play *p)
{
    render_terrain_free();                       // la texture du sol (créée en dernier)
    terrain_free(&p->terrain);                   // la grille du terrain
    track_free(&p->track);                       // les points de la piste (chargés en premier)
}
