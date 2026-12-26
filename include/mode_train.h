#ifndef MODE_TRAIN_H
#define MODE_TRAIN_H

#include "world.h"
#include "evo.h"

// L'écran d'entraînement : toute la population roule sous tes yeux
typedef struct {
    World     world;          // le circuit
    Evolution evo;            // les 200 voitures
    int       vitesse;        // 0 : x1, 1 : x10, 2 : le plus vite possible
    float     accumulator;    // temps de course à calculer, s
    float     meilleur;       // le meilleur score de la génération précédente
    float     moyenne;        // son score moyen
    bool      suivre;         // true : la caméra suit la meilleure voiture, false : on voit tout le circuit
    bool      sauve;          // true : le champion vient d'être sauvegardé
} Training;

bool training_start(Training *t, const char *circuit, const char *voiture);   // charge le circuit, crée la population ; false si erreur
void training_update(Training *t);                // une image : les touches, puis la course
void training_draw(const Training *t);            // le circuit, les voitures, le panneau
void training_free(Training *t);                  // rend la mémoire

#endif