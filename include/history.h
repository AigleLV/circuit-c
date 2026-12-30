#ifndef HISTORY_H
#define HISTORY_H

#include "evo.h"

#define LOG_DIR  "logs"              // le dossier du journal
#define LOG_FILE "logs/train.csv"    // le journal : une ligne par génération

// Les scores d'une génération
typedef struct {
    float best;            // le meilleur
    float mean;            // la moyenne
} Score;

// Les scores de toutes les générations d'un entraînement. Le tableau grandit quand il est plein
typedef struct {
    Score *pts;
    int    count;          // générations notées
    int    cap;            // places réservées (jamais moins que count)
} History;

bool history_add(History *h, float best, float mean);           // note une génération de plus ; false si plus de mémoire
void history_free(History *h);                                  // rend la mémoire, et repart de zéro
bool history_log(const Evolution *e, const char *circuit);      // ajoute la génération au journal ; false si erreur

#endif