#include <math.h>
#include <stdio.h>
#include <string.h>
#include "records.h"

// La case de ce circuit avec cette voiture, ou -1 si elle n'existe pas
static int find(const Records *rs, const char *circuit, const char *voiture)
{
    for (int i = 0; i < rs->count; i++) {
        if (strcmp(rs->list[i].circuit, circuit) == 0 && strcmp(rs->list[i].voiture, voiture) == 0) return i;
    }
    return -1;
}

// Lit les records dans le fichier. Pas de fichier : aucun record
void records_load(Records *rs, const char *path)
{
    rs->count = 0;
    FILE *f = fopen(path, "r");
    if (f == NULL) return;                       // première partie : pas encore de fichier

    char ligne[128];
    while (rs->count < RECORDS_MAX && fgets(ligne, sizeof ligne, f) != NULL) {
        Record r;
        if (sscanf(ligne, "%63s %31s %f", r.circuit, r.voiture, &r.best) != 3) continue;   // ligne abîmée : on l'ignore
        if (!isfinite(r.best) || r.best <= 0.0f) continue;                                 // temps impossible
        rs->list[rs->count] = r;                 // la prochaine case libre
        rs->count++;
    }
    fclose(f);
}

// Écrit tous les records dans le fichier. false si l'écriture a échoué
bool records_save(const Records *rs, const char *path)
{
    FILE *f = fopen(path, "w");                  // crée le fichier, ou efface l'ancien contenu
    if (f == NULL) {
        fprintf(stderr, "Erreur : impossible d'écrire %s\n", path);
        return false;
    }
    for (int i = 0; i < rs->count; i++) {
        const Record *r = &rs->list[i];
        fprintf(f, "%s %s %.9g\n", r->circuit, r->voiture, r->best);
    }
    return fclose(f) == 0;                       // fclose écrit ce qui attendait encore : il peut échouer
}

// Le record de ce circuit avec cette voiture, en secondes (0 = aucun)
float records_get(const Records *rs, const char *circuit, const char *voiture)
{
    int i = find(rs, circuit, voiture);
    return (i >= 0) ? rs->list[i].best : 0.0f;
}

// Retient le temps t s'il bat le record. true si c'est un nouveau record
bool records_update(Records *rs, const char *circuit, const char *voiture, float t)
{
    int i = find(rs, circuit, voiture);
    if (i >= 0) {                                // il y a déjà un record
        if (t >= rs->list[i].best) return false; // pas battu
        rs->list[i].best = t;
        return true;
    }
    if (rs->count == RECORDS_MAX) return false;  // plus de place
    Record *r = &rs->list[rs->count];            // premier record : la prochaine case libre
    rs->count++;
    snprintf(r->circuit, sizeof r->circuit, "%s", circuit);
    snprintf(r->voiture, sizeof r->voiture, "%s", voiture);
    r->best = t;
    return true;
}
