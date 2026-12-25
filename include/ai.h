#ifndef AI_H
#define AI_H

#include "nn.h"
#include "world.h"
#include "sensors.h"

#define AI_HIDDEN  16    // neurones dans chacune des 2 couches cachées
#define AI_OUTPUTS 2     // volant, pédales

bool     ai_create(NeuralNet *nn);                                                              // un cerveau vide : 13 -> 16 -> 16 -> 2
CarInput ai_drive(const NeuralNet *nn, const World *w, const Car *c, const Progress *p);        // ce que le cerveau décide

#endif
