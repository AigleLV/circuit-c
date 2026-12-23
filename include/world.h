#ifndef WORLD_H
#define WORLD_H

#include <stdbool.h>
#include "track.h"
#include "terrain.h"
#include "car.h"

#define WORLD_DT (1.0f / 120.0f)   // pas de temps de la physique : 120 fois par seconde

// Le monde : tout ce qui ne bouge pas. Une seule copie, partagée par toutes les voitures
typedef struct {
    Track   track;
    Terrain terrain;
} World;

bool world_load(World *w, const char *circuit);         // lit le circuit et construit le terrain ; false si erreur
void world_free(World *w);                              // rend la mémoire
void world_place(const World *w, Car *c);               // pose la voiture sur la grille de départ
void world_step(const World *w, Car *c, CarInput in);   // fait avancer UNE voiture d'un pas de physique

#endif