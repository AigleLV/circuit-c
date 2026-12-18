#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "track.h"

// Ajoute un point de contrôle, en agrandissant le tableau si besoin
static bool push_ctrl(Track *t, Vec2 p)
{
    if (t->ctrl_count == t->ctrl_cap) {                // plus de place : on agrandit
        int   new_cap = (t->ctrl_cap == 0) ? 8 : t->ctrl_cap * 2;   // 8 la première fois, puis le double
        Vec2 *tmp     = realloc(t->ctrl, new_cap * sizeof *tmp);
        if (tmp == NULL) return false;
        t->ctrl     = tmp;
        t->ctrl_cap = new_cap;
    }
    t->ctrl[t->ctrl_count++] = p;                                               // ranger p, et compter un point de plus
    return true;
}

bool track_load(Track *t, const char *path)
{
    *t = (Track){ 0 };                 // tout à zéro : pointeurs à NULL, compteurs à 0
    strcpy(t->name, "Sans nom");

    FILE *f = fopen(path, "r");
    if (f == NULL) {
        fprintf(stderr, "Erreur : impossible d'ouvrir %s\n", path);
        return false;
    }

    char ligne[256];
    int  num = 0;                      // numéro de ligne, pour les messages d'erreur
    bool ok  = true;

    while (ok && fgets(ligne, sizeof ligne, f) != NULL) {
        num++;
        ligne[strcspn(ligne, "\n")] = '\0';            // on enlève le retour à la ligne
        char *diese = strchr(ligne, '#');
        if (diese != NULL) *diese = '\0';                // on coupe le commentaire

        char mot[32];
        if (sscanf(ligne, "%31s", mot) != 1) continue; // ligne vide : on passe à la suivante

        float x, y, r;
        if (strcmp(mot, "name") == 0) {
            if (sscanf(ligne, "%*s %63s", t->name) != 1) ok = false;
        } else if (strcmp(mot, "width") == 0) {
            if (sscanf(ligne, "%*s %f", &t->width) != 1 || t->width <= 0.0f) ok = false;
        } else if (strcmp(mot, "point") == 0) {
            if (sscanf(ligne, "%*s %f %f", &x, &y) != 2) ok = false;
            else if (!push_ctrl(t, (Vec2){ x, y })) ok = false;
        } else if (strcmp(mot, "sand") == 0) {
            if (sscanf(ligne, "%*s %f %f %f", &x, &y, &r) != 3) ok = false;
            // les bacs à sable serviront à l'étape 5
        } else {
            ok = false;                                // mot inconnu : c'est une erreur 
        }
        if (!ok) fprintf(stderr, "Erreur : %s, ligne %d : %s\n", path, num, ligne);
    }
    fclose(f);

    if (ok && t->width <= 0.0f) {
        fprintf(stderr, "Erreur : %s : il manque la largeur (width)\n", path);
        ok = false;
    }
    if (ok && t->ctrl_count < 4) {
        fprintf(stderr, "Erreur : %s : il faut au moins 4 points (il y en a %d)\n", path, t->ctrl_count);
        ok = false;
    }
    // (partie 4B : construire la ligne centrale lissée ici)

    if (!ok) track_free(t);            // en cas d'erreur, on ne laisse rien traîner
    return ok;
}

void track_free(Track *t)
{
    free(t->ctrl);                     // libérer les deux tableaux
    free(t->pts);
    t->ctrl = NULL;                    // remettre les pointeurs à NULL
    t->pts  = NULL;
    t->ctrl_count = t->ctrl_cap = t->count = 0;
}