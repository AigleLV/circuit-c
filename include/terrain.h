#ifndef TERRAIN_H
#define TERRAIN_H

#include <stdbool.h>
#include "vec2.h"
#include "track.h"
#include "car.h"

typedef enum { SURF_ASPHALT, SURF_CURB, SURF_GRASS, SURF_SAND, SURF_WALL } Surface;

#define TERRAIN_CELL   0.5f    // taille d'une case, m
#define TERRAIN_MARGIN 25.0f   // herbe entre la piste et les murs, m
#define CURB_WIDTH     1.0f    // largeur des vibreurs, m
#define WALL_WIDTH     1.0f    // épaisseur des murs, m

typedef struct {
    Vec2     origin;   // coin haut-gauche de la case (0, 0), m
    int      w, h;     // nombre de cases en largeur et en hauteur
    Surface *cells;    // w * h cases, rangées ligne par ligne : cells[y * w + x]
} Terrain;

bool        terrain_build(Terrain *t, const Track *track);   // false si plus de mémoire
bool        terrain_build_parking(Terrain *t, float largeur, float hauteur);   // asphalte entouré de murs, en mètres 
Surface     terrain_at(const Terrain *t, Vec2 pos);          // la surface à cet endroit
void        terrain_free(Terrain *t);
bool        surface_on_track(Surface s);                      // asphalte ou vibreur
const char *surface_name(Surface s);                          // "asphalte", "herbe"…
void        terrain_sense(const Terrain *t, Car *c);          // le sol sous les 4 roues → la voiture
bool        terrain_collide(const Terrain *t, Car *c);        // repousse la voiture hors des murs ; true si choc

#endif