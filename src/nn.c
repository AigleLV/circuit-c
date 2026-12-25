#include <math.h>      // tanhf
#include <stdlib.h>    // calloc, free
#include "nn.h"

// Prépare un réseau : retient la taille des couches, et réserve la place des poids (tous à 0). false si erreur
bool nn_create(NeuralNet *nn, int n_layers, const int *sizes)
{
    *nn = (NeuralNet){ 0 };                                   // params à NULL : nn_free est toujours possible
    if (n_layers < 2 || n_layers > NN_MAX_LAYERS) return false;
    for (int l = 0; l < n_layers; l++) {
        if (sizes[l] < 1 || sizes[l] > NN_MAX_NEURONS) return false;
        nn->sizes[l] = sizes[l];
    }
    nn->n_layers = n_layers;

    // Chaque neurone a un poids par neurone de la couche d'avant, plus un biais
    for (int l = 1; l < n_layers; l++) {
        nn->n_params += sizes[l] * (sizes[l - 1] + 1);
    }
    nn->params = calloc(nn->n_params, sizeof *nn->params);    // calloc : comme malloc, mais rempli de zéros
    return nn->params != NULL;
}

// Rend la mémoire des poids
void nn_free(NeuralNet *nn)
{
    free(nn->params);
    nn->params = NULL;
}

// Tire tous les poids au hasard (Xavier) : plus un neurone a d'entrées, plus ses poids sont petits
void nn_random(NeuralNet *nn, Rng *r)
{
    float *w = nn->params;
    for (int l = 1; l < nn->n_layers; l++) {
        int   n   = nn->sizes[l - 1];                         // nombre d'entrées de chaque neurone de cette couche
        float max = 1.0f / sqrtf(n);
        for (int k = 0; k < nn->sizes[l] * (n + 1); k++) {    // tous les poids et biais de la couche
            *w = rng_float(r, -max, max);
            w++;                                              // case suivante
        }
    }
}

// UN neurone : chaque entrée fois son poids, plus le biais, le tout écrasé entre -1 et 1
static float neuron(const float *w, const float *in, int n)
{
    float somme = w[n];                                       // le biais, rangé juste après les n poids
    for (int i = 0; i < n; i++) somme += w[i] * in[i];
    return tanhf(somme);
}

// Fait passer les entrées dans tout le réseau, couche après couche, jusqu'aux sorties
void nn_forward(const NeuralNet *nn, const float *in, float *out)
{
    float avant[NN_MAX_NEURONS];                              // les valeurs de la couche d'avant
    float ici[NN_MAX_NEURONS];                                // celles de la couche qu'on calcule
    const float *w = nn->params;                              // les poids du neurone en cours

    for (int i = 0; i < nn->sizes[0]; i++) avant[i] = in[i];  // la couche 0, ce sont les entrées
    for (int l = 1; l < nn->n_layers; l++) {
        int n = nn->sizes[l - 1];                             // nombre d'entrées de chaque neurone de cette couche
        for (int j = 0; j < nn->sizes[l]; j++) {
            ici[j] = neuron(w, avant, n);
            w += n + 1;                                       // on saute ses poids et son biais : neurone suivant
        }
        for (int j = 0; j < nn->sizes[l]; j++) avant[j] = ici[j];   // cette couche devient « celle d'avant »
    }
    for (int i = 0; i < nn->sizes[nn->n_layers - 1]; i++) out[i] = avant[i];
}