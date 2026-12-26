#include <stdio.h>
#include <stdlib.h>    // qsort
#include <string.h>    // memset, memcpy
#include "evo.h"

// ============================================================
//  LA POPULATION
// ============================================================

// Crée 200 cerveaux au hasard et lit les réglages de la voiture. false si erreur
bool evo_create(Evolution *e, const char *voiture, uint32_t graine)
{
    memset(e, 0, sizeof *e);                             // tout à zéro : evo_free est toujours possible
    Car modele;
    car_init(&modele, (Vec2){ 0.0f, 0.0f }, 0.0f);
    if (!car_params_load(&modele.params, voiture)) return false;
    e->params = modele.params;

    rng_seed(&e->rng, graine);
    for (int i = 0; i < EVO_POP; i++) {
        if (!ai_create(&e->pop[i].nn) || !ai_create(&e->enfants[i])) {
            fprintf(stderr, "Erreur : plus de mémoire pour les cerveaux\n");
            evo_free(e);
            return false;
        }
        nn_random(&e->pop[i].nn, &e->rng);               // des poids au hasard
    }
    e->generation = 1;
    return true;
}

// Rend la mémoire de tous les cerveaux
void evo_free(Evolution *e)
{
    for (int i = 0; i < EVO_POP; i++) {
        nn_free(&e->pop[i].nn);
        nn_free(&e->enfants[i]);
    }
}

// ============================================================
//  ROULER ET NOTER
// ============================================================

// Met toutes les voitures sur la grille, avec un score de zéro. Les cerveaux ne changent pas
void evo_start(Evolution *e, const World *w)
{
    for (int i = 0; i < EVO_POP; i++) {
        Agent *a = &e->pop[i];
        world_place(w, &a->car);
        a->car.params = e->params;                       // APRÈS world_place, qui remet les réglages par défaut
        progress_init(&a->progress, &w->track, a->car.pos);
        a->best  = a->stuck = a->off = a->fitness = 0.0f;
        a->alive = true;
    }
    e->time = 0.0f;
}

// Un pas pour UNE voiture : elle décide, elle bouge, puis on met son score à jour
static void agent_step(Agent *a, const World *w)
{
    // 1. Le cerveau décide, la voiture bouge
    CarInput in = ai_drive(&a->nn, w, &a->car, &a->progress);
    world_step(w, &a->car, in);
    progress_update(&a->progress, &w->track, a->car.pos);

    // 2. A-t-elle avancé d'au moins 50 cm depuis la dernière fois ?
    if (a->progress.total > a->best + 0.5f) {
        a->best  = a->progress.total;
        a->stuck = 0.0f;
    } else {
        a->stuck += WORLD_DT;
    }
    if (a->stuck > EVO_STUCK) a->alive = false;          // coincée, ou à contresens : inutile de continuer

    // 3. Son score : les mètres parcourus, moins une pénalité pour le temps passé dans l'herbe
    if (!surface_on_track(terrain_at(&w->terrain, a->car.pos))) a->off += WORLD_DT;
    a->fitness = a->best - EVO_OFF_PENALTY * a->off;
}

// Un pas pour toutes les voitures qui roulent encore. false quand la génération est finie
bool evo_step(Evolution *e, const World *w)
{
    int en_vie = 0;
    for (int i = 0; i < EVO_POP; i++) {
        if (!e->pop[i].alive) continue;                  // déjà arrêtée : on passe à la suivante
        agent_step(&e->pop[i], w);
        en_vie++;
    }
    e->time += WORLD_DT;
    return en_vie > 0 && e->time < EVO_TIME;
}

// ============================================================
//  ÉVOLUER
// ============================================================

// Pour qsort : négatif si x doit passer avant y. Ici, le meilleur score d'abord
static int compare(const void *x, const void *y)
{
    const Agent *a = x;
    const Agent *b = y;
    if (a->fitness > b->fitness) return -1;
    if (a->fitness < b->fitness) return 1;
    return 0;
}

// Le tournoi : on tire 5 voitures au hasard, la meilleure gagne et devient parent
static const Agent *tournament(Evolution *e)
{
    const Agent *best = &e->pop[rng_next(&e->rng) % EVO_POP];
    for (int k = 1; k < EVO_TOURNAMENT; k++) {
        const Agent *a = &e->pop[rng_next(&e->rng) % EVO_POP];
        if (a->fitness > best->fitness) best = a;
    }
    return best;
}

// Fabrique un enfant : chaque poids vient d'un des deux parents, puis change parfois un peu
static void make_child(NeuralNet *enfant, const NeuralNet *a, const NeuralNet *b, Rng *r)
{
    for (int k = 0; k < enfant->n_params; k++) {
        // 1. Croisement : pile, le poids du parent a ; face, celui du parent b
        if (rng_float(r, 0.0f, 1.0f) < 0.5f) enfant->params[k] = a->params[k];
        else                                 enfant->params[k] = b->params[k];

        // 2. Mutation : une fois sur dix, on ajoute un petit nombre au hasard
        if (rng_float(r, 0.0f, 1.0f) < EVO_MUT_RATE) enfant->params[k] += EVO_MUT_SIZE * rng_gauss(r);
    }
}

// Remplace la population par la génération suivante
void evo_next(Evolution *e)
{
    // 1. On trie : la meilleure voiture dans la case 0
    qsort(e->pop, EVO_POP, sizeof e->pop[0], compare);

    // 2. On remplit les 200 cerveaux de la génération suivante
    for (int i = 0; i < EVO_POP; i++) {
        NeuralNet *enfant = &e->enfants[i];
        if (i < EVO_ELITE) {                             // les 5 meilleurs : copiés tels quels
            memcpy(enfant->params, e->pop[i].nn.params, enfant->n_params * sizeof enfant->params[0]);
        } else {                                         // les autres : deux parents, un enfant
            const Agent *a = tournament(e);
            const Agent *b = tournament(e);
            make_child(enfant, &a->nn, &b->nn, &e->rng);
        }
    }

    // 3. On échange : les enfants prennent le volant, les anciens cerveaux seront réécrits la prochaine fois
    for (int i = 0; i < EVO_POP; i++) {
        NeuralNet ancien = e->pop[i].nn;
        e->pop[i].nn     = e->enfants[i];
        e->enfants[i]    = ancien;
    }
    e->generation++;
}


// ============================================================
//  RÉSULTATS
// ============================================================

// La voiture qui a le meilleur score
const Agent *evo_best(const Evolution *e)
{
    const Agent *best = &e->pop[0];
    for (int i = 1; i < EVO_POP; i++) {
        if (e->pop[i].fitness > best->fitness) best = &e->pop[i];
    }
    return best;
}

// Le score moyen de la population
float evo_mean(const Evolution *e)
{
    float somme = 0.0f;
    for (int i = 0; i < EVO_POP; i++) somme += e->pop[i].fitness;
    return somme / EVO_POP;
}