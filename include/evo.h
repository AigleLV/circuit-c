#ifndef EVO_H
#define EVO_H

#include "ai.h"

#define EVO_POP         200      // voitures par génération
#define EVO_TIME        60.0f    // durée max d'une génération, s
#define EVO_STUCK       3.0f     // une voiture qui n'avance plus pendant 3 s est arrêtée
#define EVO_OFF_PENALTY 30.0f    // points perdus par seconde hors de la piste

// Une voiture de la population : son cerveau, où elle en est, et son score
typedef struct {
    NeuralNet nn;          // son cerveau
    Car       car;
    Progress  progress;
    float     best;        // le plus loin qu'elle soit allée, m
    float     stuck;       // depuis combien de temps elle n'avance plus, s
    float     off;         // temps passé hors de la piste, s
    float     fitness;     // son score
    bool      alive;       // roule-t-elle encore ?
} Agent;

// Toute la population
typedef struct {
    Agent     pop[EVO_POP];
    CarParams params;      // les réglages de la voiture, les mêmes pour toutes
    Rng       rng;         // tout le hasard de l'entraînement vient d'ici
    int       generation;  // 1, 2, 3…
    float     time;        // temps écoulé dans cette génération, s
} Evolution;

bool         evo_create(Evolution *e, const char *voiture, uint32_t graine);   // 200 cerveaux au hasard ; false si erreur
void         evo_free(Evolution *e);                      // rend la mémoire
void         evo_start(Evolution *e, const World *w);     // toutes les voitures au départ, scores à zéro
bool         evo_step(Evolution *e, const World *w);      // un pas pour toutes ; false quand la génération est finie
const Agent *evo_best(const Evolution *e);                // la voiture qui a le meilleur score
float        evo_mean(const Evolution *e);                // le score moyen

#endif