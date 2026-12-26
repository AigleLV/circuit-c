#include <stdio.h>
#include <time.h>      // clock
#include "train.h"
#include "evo.h"

#define GRAINE 1       // change la graine : une autre population, un autre entraînement

// Fait rouler une génération sans fenêtre, et affiche les scores
int train_run(const char *circuit, const char *voiture)
{
    static Evolution evo;                                // static : gros tableau, hors de la pile
    World w;
    if (!world_load(&w, circuit)) return 1;
    if (!evo_create(&evo, voiture, GRAINE)) {
        world_free(&w);
        return 1;
    }

    clock_t debut = clock();
    evo_start(&evo, &w);
    while (evo_step(&evo, &w)) { }                       // tout le travail est dans evo_step
    double calcul = (double)(clock() - debut) / CLOCKS_PER_SEC;

    const Agent *best = evo_best(&evo);
    printf("%s, génération %d : %.1f s de course, calculées en %.2f s\n", w.track.name, evo.generation, evo.time, calcul);
    printf("Meilleur score : %.0f (%.0f m, %.1f s hors piste)\n", best->fitness, best->best, best->off);
    printf("Score moyen    : %.0f\n", evo_mean(&evo));

    evo_free(&evo);
    world_free(&w);
    return 0;
}