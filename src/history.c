#include <stdio.h>
#include <stdlib.h>    // realloc, free
#include "history.h"

// Note les scores d'une génération, à la suite des autres. false s'il n'y a plus de mémoire
bool history_add(History *h, float best, float mean)
{
    if (h->count == h->cap) {                            // plein : on double la place
        int    cap = (h->cap == 0) ? 64 : 2 * h->cap;
        Score *tmp = realloc(h->pts, cap * sizeof *tmp);
        if (tmp == NULL) return false;                   // l'ancien tableau est toujours là
        h->pts = tmp;
        h->cap = cap;
    }
    h->pts[h->count] = (Score){ best, mean };
    h->count++;                                          // une génération de plus
    return true;
}

// Rend la mémoire, et repart de zéro
void history_free(History *h)
{
    free(h->pts);
    *h = (History){ 0 };
}

// Ajoute une ligne au journal : la génération qui vient de finir, et les réglages utilisés. false si erreur
bool history_log(const Evolution *e, const char *circuit)
{
    FILE *f = fopen(LOG_FILE, "a");                      // a : écrire à la suite, sans effacer
    if (f == NULL) return false;

    fseek(f, 0, SEEK_END);                               // aller à la fin du fichier
    if (ftell(f) == 0) {                                 // fichier vide : les titres d'abord
        fprintf(f, "circuit,voiture,graine,generation,meilleur,moyenne,population,elite,tournoi,mutation,force\n");
    }
    fprintf(f, "%s,%s,%d,%d,%.1f,%.1f,%d,%d,%d,%g,%g\n",
            circuit, e->params.name, EVO_SEED, e->generation, evo_best(e)->fitness, evo_mean(e),
            EVO_POP, EVO_ELITE, EVO_TOURNAMENT, EVO_MUT_RATE, EVO_MUT_SIZE);
    return fclose(f) == 0;
}







