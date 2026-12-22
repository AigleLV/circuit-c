#ifndef GHOST_H
#define GHOST_H

#include <stdbool.h>
#include "vec2.h"
#include "car.h"

#define GHOST_DIR  "fantomes"   // le dossier des fantômes
#define GHOST_STEP 0.05f     // un point toutes les 0,05 s (20 par seconde)
#define GHOST_MAX  4000      // nombre max de points : 200 s de tour

typedef struct {
    float t;                 // moment du tour, s
    Vec2  pos;               // où était la voiture, m
    float heading;           // et son orientation, rad
} GhostPoint;

typedef struct {
    GhostPoint pts[GHOST_MAX];
    int        count;        // nombre de points
    float      time;         // temps du tour complet, s (0 = pas de fantôme)
} Ghost;

void ghost_record(Ghost *g, float t, const Car *c);                    // note la position de la voiture au temps t
bool ghost_at(const Ghost *g, float t, Vec2 *pos, float *heading);     // où est le fantôme au temps t ; false s'il n'y en a pas
bool ghost_save(const Ghost *g, const char *path);                     // false si l'écriture a échoué
void ghost_load(Ghost *g, const char *path);                           // pas de fichier, ou abîmé : pas de fantôme

#endif