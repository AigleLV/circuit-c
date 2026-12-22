#ifndef RECORDS_H
#define RECORDS_H

#include <stdbool.h>

#define RECORDS_FILE "records.txt"
#define RECORDS_MAX  64      // nombre max de records (circuits x voitures)

typedef struct {
    char  circuit[64];       // nom du circuit
    char  voiture[32];       // nom de la voiture
    float best;              // meilleur tour, s
} Record;

typedef struct {
    Record list[RECORDS_MAX];
    int    count;            // nombre de cases remplies
} Records;

void  records_load(Records *rs, const char *path);         // pas de fichier : aucun record
bool  records_save(const Records *rs, const char *path);   // false si l'écriture a échoué
float records_get(const Records *rs, const char *circuit, const char *voiture);         // le record, s (0 = aucun)
bool  records_update(Records *rs, const char *circuit, const char *voiture, float t);   // true si t est un nouveau record

#endif