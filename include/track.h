#ifndef TRACK_H
#define TRACK_H

#include <stdbool.h>
#include "vec2.h"

// Un point de la ligne centrale, après lissage (partie 4B)
typedef struct {
    Vec2  pos;       // position, m
    Vec2  tangent;   // direction de la piste (longueur 1)
    Vec2  normal;    // vers la droite de la piste (longueur 1)
    float s;         // distance depuis la ligne de départ, m
} TrackPoint;

typedef struct {
    char        name[64];
    float       width;        // largeur de la piste, m
    Vec2       *ctrl;         // points de contrôle lus dans le fichier
    int         ctrl_count;   // nombre de points rangés
    int         ctrl_cap;     // place réservée (pour realloc)
    TrackPoint *pts;          // ligne centrale lissée (partie 4B)
    int         count;
    float       length;       // longueur d'un tour, m (partie 4B)
} Track;

bool track_load(Track *t, const char *path);   // false en cas d'erreur (message affiché)
void track_free(Track *t);

#endif