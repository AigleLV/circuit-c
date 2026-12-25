#ifndef NN_H
#define NN_H

#include <stdbool.h>
#include "rng.h"

#define NN_MAX_LAYERS  8     // nombre max de couches
#define NN_MAX_NEURONS 64    // nombre max de neurones dans une couche

// Un réseau de neurones : des couches, et tous leurs poids à la suite dans un seul tableau
typedef struct {
    int    n_layers;                 // nombre de couches, entrée comprise
    int    sizes[NN_MAX_LAYERS];     // nombre de neurones de chaque couche (sizes[0] = nombre d'entrées)
    int    n_params;                 // nombre total de poids et de biais
    float *params;                   // pour chaque neurone : ses poids, puis son biais
} NeuralNet;

bool nn_create(NeuralNet *nn, int n_layers, const int *sizes);        // tous les poids à 0 ; false si erreur
void nn_free(NeuralNet *nn);                                          // rend la mémoire
void nn_random(NeuralNet *nn, Rng *r);                                // tire tous les poids au hasard
void nn_forward(const NeuralNet *nn, const float *in, float *out);    // calcule les sorties à partir des entrées
bool nn_save(const NeuralNet *nn, const char *path);                  // écrit le réseau dans un fichier ; false si erreur
bool nn_load(NeuralNet *nn, const char *path);                        // crée un réseau à partir d'un fichier ; false si absent ou abîmé

#endif