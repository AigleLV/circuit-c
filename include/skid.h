#ifndef SKID_H
#define SKID_H

#include <stdbool.h>
#include "vec2.h"
#include "car.h"

#define SKID_MAX 10000          // nombre max de traits gardés en mémoire

typedef struct {
    Vec2 a, b;                 // début et fin d'un trait de pneu, m
} SkidSegment;

typedef struct {
    SkidSegment seg[SKID_MAX];
    int  next;                 // case où écrire le prochain trait
    int  count;                // nombre de cases remplies (jamais plus que SKID_MAX)
    Vec2 last[4];              // position de chaque roue au dernier appel
    bool was_sliding[4];       // chaque roue glissait-elle au dernier appel ?
} Skids;

void skids_init(Skids *s);
void skids_update(Skids *s, const Car *c);

#endif