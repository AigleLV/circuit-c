#include <math.h>      // atan2f
#include <stdio.h>
#include "world.h"

// Lit le circuit et construit son terrain. false si erreur (message affiché)
bool world_load(World *w, const char *circuit)
{
    if (!track_load(&w->track, circuit)) return false;       // le message d'erreur est déjà affiché
    if (!terrain_build(&w->terrain, &w->track)) {
        fprintf(stderr, "Erreur : plus de mémoire pour le terrain\n");
        track_free(&w->track);                                     // ce qui a déjà réussi doit être libéré
        return false;
    }
    return true;
}

// Rend la mémoire du circuit et du terrain
void world_free(World *w)
{
    terrain_free(&w->terrain);
    track_free(&w->track);
}

// Pose la voiture 8 m derrière la ligne de départ, dans le sens de la piste
void world_place(const World *w, Car *c)
{
    const TrackPoint *depart = &w->track.pts[0];
    Vec2  pos = vec2_sub(depart->pos, vec2_scale(depart->tangent, 8.0f));   // 8 m en arrière
    float cap = atan2f(depart->tangent.y, depart->tangent.x);               // l'angle de la tangente
    car_init(c, pos, cap);
}

// Un pas de physique pour une voiture : le sol sous les roues, la voiture, puis les murs
void world_step(const World *w, Car *c, CarInput in)
{
    terrain_sense(&w->terrain, c);
    car_update(c, in, WORLD_DT);
    terrain_collide(&w->terrain, c);
}