#ifndef AI_H
#define AI_H

#include "nn.h"
#include "world.h"
#include "sensors.h"

#define AI_HIDDEN  16    // neurones dans chacune des 2 couches cachées
#define AI_OUTPUTS 2     // volant, pédales
#define AI_DIR  "brains"               // le dossier des cerveaux
#define AI_FILE "brains/favori.bin"    // le cerveau sauvegardé avec la touche S


void     ai_path(char *buf, int size, const char *circuit, const char *voiture);   // le fichier du champion : "brains/Ovale_GT.bin"
bool     ai_load(NeuralNet *nn, const char *path);   // remplace nn par le cerveau du fichier ; false (et nn inchangé) si erreur
bool     ai_create(NeuralNet *nn);                                                              // un cerveau vide : 13 -> 16 -> 16 -> 2
CarInput ai_drive(const NeuralNet *nn, const World *w, const Car *c, const Progress *p);        // ce que le cerveau décide

#endif
