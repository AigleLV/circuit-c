#ifndef PROGRESS_H
#define PROGRESS_H

#include "track.h"

// Où en est une voiture sur le circuit
typedef struct {
    int   i;       // le point de la ligne centrale le plus proche de la voiture
    float s;       // sa distance depuis la ligne de départ, m (repart de 0 à chaque tour)
    float total;   // chemin parcouru le long de la piste, m (ne repart jamais de 0 ; baisse à contresens)
} Progress;

void progress_init(Progress *p, const Track *t, Vec2 pos);     // au départ : cherche sur tout le circuit
void progress_update(Progress *p, const Track *t, Vec2 pos);   // à chaque pas : cherche autour du dernier point

#endif