#include <math.h>      // tanhf
#include <stdlib.h>    // calloc, free
#include <stdio.h>     // fopen, fwrite, fread
#include <string.h>    // memcmp
#include "nn.h"

static const char SIGNATURE[4] = { 'N', 'N', '0', '1' };      // les 4 premiers octets d'un fichier de cerveau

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

// Écrit le réseau en binaire : la signature, la taille des couches, puis tous les poids. false si l'écriture a échoué
bool nn_save(const NeuralNet *nn, const char *path)
{
    FILE *f = fopen(path, "wb");                              // w : écrire, b : binaire
    if (f == NULL) return false;
    fwrite(SIGNATURE,     1,                     4,            f);
    fwrite(&nn->n_layers, sizeof nn->n_layers,   1,            f);
    fwrite(nn->sizes,     sizeof nn->sizes[0],   nn->n_layers, f);     // les tailles des couches
    fwrite(nn->params,    sizeof nn->params[0],  nn->n_params, f);     // les poids
    bool ok = !ferror(f);                                     // une écriture a-t-elle échoué ? (disque plein…)
    if (fclose(f) != 0) ok = false;
    return ok;
}

// Relit un réseau dans le même ordre. En cas d'erreur, nn reste vide. false si le fichier est absent ou abîmé
bool nn_load(NeuralNet *nn, const char *path)
{
    *nn = (NeuralNet){ 0 };
    FILE *f = fopen(path, "rb");                              // r : lire, b : binaire
    if (f == NULL) return false;

    char signature[4];
    int  n = 0;
    int  sizes[NN_MAX_LAYERS];
    bool ok = fread(signature, 1, 4, f) == 4 && memcmp(signature, SIGNATURE, 4) == 0;       // un fichier de cerveau ?
    ok = ok && fread(&n, sizeof n, 1, f) == 1 && n >= 2 && n <= NN_MAX_LAYERS;              // combien de couches ?
    ok = ok && fread(sizes, sizeof sizes[0], n, f) == (size_t)n;                            // leurs tailles
    ok = ok && nn_create(nn, n, sizes);                                                     // la place des poids
    ok = ok && fread(nn->params, sizeof nn->params[0], nn->n_params, f) == (size_t)nn->n_params;   // les poids
    for (int i = 0; ok && i < nn->n_params; i++) ok = isfinite(nn->params[i]);              // de vrais nombres, tous ?
    fclose(f);
    if (!ok) nn_free(nn);
    return ok;
}





