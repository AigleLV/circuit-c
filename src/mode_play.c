#include <stdio.h>     // printf
#include "raylib.h"

#include "mode_play.h"
#include "car.h"
#include "render.h"
#include "skid.h"
#include "world.h"
#include "race.h"
#include "records.h"
#include "sensors.h"
#include "ai.h"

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

// Le fichier du fantôme de ce circuit avec cette voiture : "fantomes/Ovale_GT.txt"
static void ghost_path(const Play *p, char *buf, int size)
{
    snprintf(buf, size, "%s/%s_%s.txt", GHOST_DIR, p->world.track.name, p->car.params.name);
}

// Donne au cerveau des poids au hasard. Le numéro sert de graine : le cerveau 12 est toujours le même
static void new_brain(Play *p, int numero)
{
    Rng r;
    rng_seed(&r, numero);
    nn_random(&p->cerveau, &r);
    p->numero = numero;
    p->sauve  = false;
}

// ============================================================
//  LA COURSE
// ============================================================

// Charge le circuit (NULL = parking) et la voiture, puis place tout au départ. false si erreur
bool play_start(Play *p, const char *circuit, const char *voiture)
{
    p->libre = (circuit == NULL);                           // pas de circuit : le parking
    if (p->libre) {
        p->world.track = (Track){ 0 };                            // un circuit vide : aucun point
        if (!terrain_build_parking(&p->world.terrain, PARKING_W, PARKING_H)) {
            fprintf(stderr, "Erreur : plus de mémoire pour le parking\n");
            return false;
        }
        render_terrain_init(&p->world.terrain, NULL);             // NULL : dessine un parking
    } 
    else {
        if (!world_load(&p->world, circuit)) return false;      // le message d'erreur est déjà affiché
        render_terrain_init(&p->world.terrain, &p->world.track);            // le décor, dessiné une seule fois
        printf("Circuit %s : %.0f m\n", p->world.track.name, p->world.track.length);
    }

    if (!ai_create(&p->cerveau)) {
        fprintf(stderr, "Erreur : plus de mémoire pour le cerveau\n");
        play_free(p);
        return false;
    }
    new_brain(p, 1);
    p->ia       = false;        // au début, c'est toi qui conduis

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

// Donne le volant au champion entraîné sur ce circuit avec cette voiture. false s'il n'y en a pas
bool play_watch(Play *p)
{
    char path[128];
    ai_path(path, sizeof path, p->world.track.name, p->car.params.name);
    if (!ai_load(&p->cerveau, path)) return false;
    p->ia     = true;                            // c'est l'IA qui conduit
    p->numero = 0;                               // 0 : ce cerveau vient d'un fichier
    p->sauve  = true;
    play_restart(p);                             // tout le monde sur la grille
    return true;
}


// Recommence : voiture sur la grille, chrono et traces à zéro
void play_restart(Play *p)
{
    if (p->libre) car_init(&p->car, (Vec2){ 0.0f, 0.0f }, 0.0f);   // au milieu du parking, cap 0
    else world_place(&p->world, &p->car);
    car_params_load(&p->car.params, p->voiture);   // APRÈS car_init, qui remet les valeurs par défaut
    if (!p->libre) {
        race_init(&p->race, &p->world.track, &p->car);
        progress_init(&p->progress, &p->world.track, p->car.pos);
    }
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
    
    if (IsKeyPressed(KEY_I) && !p->libre) {                 // I : l'IA prend le volant, ou te le rend
        p->ia = !p->ia;
        play_restart(p);
    }
    if (IsKeyPressed(KEY_N) && p->ia) {                     // N : cerveau suivant
        new_brain(p, p->numero + 1);
        play_restart(p);
    }
    if (IsKeyPressed(KEY_S) && p->ia) {                     // S : sauvegarder ce cerveau
        MakeDirectory(AI_DIR);
        p->sauve = nn_save(&p->cerveau, AI_FILE);
    }
    if (IsKeyPressed(KEY_L) && p->ia && ai_load(&p->cerveau, AI_FILE)) {     // L : reprendre le cerveau sauvegardé
        p->numero = 0;
        p->sauve  = true;
        play_restart(p);
    }

    p->zoom *= 1.0f + 0.1f * GetMouseWheelMove();           // molette : +10 % par cran
    if (p->zoom < 0.2f) p->zoom = 0.2f;
    if (p->zoom > 3.0f) p->zoom = 3.0f;

    // 2. Physique, toujours par pas de DT
    bool fini = false;
    p->accumulator += GetFrameTime();
    if (p->accumulator > 0.25f) p->accumulator = 0.25f;
    while (p->accumulator >= WORLD_DT && !fini) {
        if (p->ia) p->input = ai_drive(&p->cerveau, &p->world, &p->car, &p->progress);   // l'IA décide 120 fois par seconde
        world_step(&p->world, &p->car, p->input);
        if (!p->libre) progress_update(&p->progress, &p->world.track, p->car.pos);
        if (!p->libre && race_update(&p->race, &p->world.track, &p->world.terrain, &p->car, WORLD_DT)) {   // un tour vient de finir
            bool compte = p->race.last_valid && !p->ia;      // les tours de l'IA ne battent pas tes records
            if (compte && records_update(rs, p->world.track.name, p->car.params.name, p->race.last_lap)) {
                p->new_record = true;
                records_save(rs, RECORDS_FILE);              // tout de suite : rien n'est perdu
            }
            if (compte && (p->ghost.time == 0.0f || p->race.last_lap < p->ghost.time)) {   // 1er tour valide, ou meilleur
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
        p->accumulator -= WORLD_DT;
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
            float rays[SENSOR_RAYS];
            sensors_rays(&p->world, &p->car, rays);
            render_rays(&p->car, rays);

            if (!p->libre) {
                render_track_debug(&p->world.track);
                render_race_debug(&p->world.track, &p->race);
                render_progress(&p->world.track, &p->car, &p->progress);
            }
        }
    render_end_world();                          // ce qui suit reste fixe à l'écran
    if (!p->libre) render_race_hud(&p->race);
    
    if (p->debug && !p->libre) {
        float entrees[SENSOR_COUNT];
        sensors_read(&p->world, &p->car, &p->progress, entrees);
        render_inputs(entrees, &p->progress, &p->world.track);
    }

    if (p->ia) render_ai(p->numero, p->progress.total, p->sauve);
    if (p->show_hud) {
        render_hud(&p->car, p->input);
        render_telemetry(&p->car);
    }
}

// Rend la mémoire du circuit
void play_free(Play *p)
{
    render_terrain_free();                       // la texture du sol (créée en dernier)
    world_free(&p->world);
    nn_free(&p->cerveau);
}
