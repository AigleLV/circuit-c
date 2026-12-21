#ifndef RENDER_H
#define RENDER_H

#include "car.h"
#include "skid.h"
#include "track.h"
#include "terrain.h"
#include "race.h"

void render_begin_world(const Car *suivie, float zoom);   // la caméra suit la voiture
void render_end_world(void);
void render_track(const Track *t);

void render_telemetry(const Car *c);
void render_skids(const Skids *s);

void render_hud(const Car *c, CarInput in);
void render_car(const Car *c);
void render_race_hud(const Race *r);                           // le panneau de course, en haut au milieu

void render_car_debug(const Car *c);
void render_track_debug(const Track *t);
void render_race_debug(const Track *t, const Race *r);       // les portes (la prochaine en jaune)

void render_terrain_init(const Terrain *t, const Track *tr);   // dessine le terrain UNE fois dans une texture
void render_terrain(void);                                      // affiche la texture (à chaque image)
void render_terrain_free(void);                                 // rend la mémoire de la carte graphique

#endif
