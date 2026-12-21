#ifndef RACE_H
#define RACE_H

#include <stdbool.h>
#include "track.h"
#include "terrain.h"
#include "car.h"

#define RACE_CP_SPACING  40.0f   // un checkpoint tous les ~40 m
#define RACE_MAX_CP      64      // nombre max de checkpoints
#define RACE_GATE_MARGIN 3.0f    // une porte déborde de 3 m de chaque côté de la piste
#define RACE_SECTORS     3       // le tour est coupé en 3 secteurs
#define RACE_MAX_LAPS    20      // on garde les temps des 20 premiers tours

typedef struct {
    int   cp[RACE_MAX_CP];   // les portes : indices dans track->pts (cp[0] = 0 = ligne de départ)
    int   cp_count;          // nombre de portes
    int   next;              // la prochaine porte à franchir
    Vec2  prev_pos;          // position de la voiture au pas précédent
    bool  started;           // le chrono tourne (on a franchi la ligne une 1re fois)
    bool  valid;             // le tour en cours est-il encore valide ?
    int   laps;              // tours terminés
    float lap_time;          // chrono du tour en cours, s
    float last_lap;          // dernier tour terminé, s (0 = aucun)
    bool  last_valid;        // ce dernier tour était-il valide ?
    float best_lap;          // meilleur tour VALIDE, s (0 = aucun)
    
    int   sector;                      // secteur en cours : 0, 1 ou 2
    float sector_start;                // valeur de lap_time au début du secteur en cours, s
    float sector_time[RACE_SECTORS];   // dernier temps de chaque secteur, s (0 = jamais fini)
    bool  sector_best[RACE_SECTORS];   // ce dernier temps a-t-il battu le record du secteur ?
    float best_sector[RACE_SECTORS];   // record de chaque secteur, s (0 = aucun)

    float lap_times[RACE_MAX_LAPS];    // le temps de chaque tour terminé, s
    bool  lap_valid[RACE_MAX_LAPS];    // ... et s'il était valide    
} Race;

void race_init(Race *r, const Track *t, const Car *car);
bool race_update(Race *r, const Track *t, const Terrain *ter, const Car *car, float dt);  // true : un tour vient de finir
void format_time(float t, char *buf, int size);   // 65.4321 s → "1:05.432"

#endif