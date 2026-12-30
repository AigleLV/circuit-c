#include <stdio.h>
#include <time.h>      // clock
#include "train.h"
#include "history.h"

#define GENERATIONS 40     // combien de générations

// Entraîne l'IA sans fenêtre, et sauvegarde le meilleur cerveau
int train_run(const char *circuit, const char *voiture)
{
    static Evolution evo;                                // static : gros tableau, hors de la pile
    World w;
    if (!world_load(&w, circuit)) return 1;
    if (!evo_create(&evo, voiture, EVO_SEED)) {
        world_free(&w);
        return 1;
    }

    char path[128];                                      // un fichier par circuit et par voiture
    ai_path(path, sizeof path, w.track.name, evo.params.name);

    bool    ok    = true;                                // le dernier cerveau a-t-il pu être sauvegardé ?
    bool    journal = true;                              // la dernière ligne du journal a-t-elle pu être écrite ?
    clock_t debut = clock();
    while (evo.generation <= GENERATIONS) {
        evo_start(&evo, &w);                             // toutes les voitures au départ
        while (evo_step(&evo, &w)) { }                   // tout le travail est dans evo_step

        const Agent *best = evo_best(&evo);
        if (evo.generation == 1 || evo.generation % 5 == 0) {
            printf("Génération %3d : meilleur %5.0f (%.0f m, %.1f s hors piste), moyenne %4.0f\n",
                   evo.generation, best->fitness, best->best, best->off, evo_mean(&evo));
        }
        ok = nn_save(&best->nn, path);                // à chaque génération : on peut arrêter quand on veut
        journal = history_log(&evo, w.track.name);       // AVANT evo_next        
        evo_next(&evo);                                  // la génération suivante
    }
    printf("%s : %.1f s de calcul\n", w.track.name, (double)(clock() - debut) / CLOCKS_PER_SEC);
    if (ok) printf("Meilleur cerveau sauvegardé dans %s\n", path);
    else    fprintf(stderr, "Erreur : impossible d'écrire %s\n", path);
    if (journal) printf("Scores ajoutés dans %s\n", LOG_FILE);
    else         fprintf(stderr, "Erreur : impossible d'écrire %s\n", LOG_FILE);

    evo_free(&evo);
    world_free(&w);
    return ok ? 0 : 1;
}