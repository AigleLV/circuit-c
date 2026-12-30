#ifndef EVAL_H
#define EVAL_H

#include "ai.h"

#define EVAL_TIME 300.0f     // durée de l'examen sur chaque circuit, s

// Le résultat d'un cerveau sur un circuit
typedef struct {
    float total;     // mètres parcourus le long de la piste
    float off;       // temps passé hors de la piste, s
    int   laps;      // tours terminés
    float best;      // meilleur tour valide, s (0 = aucun)
} Exam;

Exam eval_drive(const NeuralNet *nn, const World *w, const CarParams *voiture);                       // un cerveau, un circuit
int  eval_run(const char *cerveau, const char *voiture, const char *const circuits[], int n);         // tous les circuits ; 0 si tout va bien

#endif

