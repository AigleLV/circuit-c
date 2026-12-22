#include "ghost.h"
#include <stdio.h>

// ============================================================
//  ENREGISTRER ET REJOUER
// ============================================================

// Note la position de la voiture au temps t du tour (un point toutes les GHOST_STEP secondes)
void ghost_record(Ghost *g, float t, const Car *c)
{
    if (t == 0.0f) g->count = 0;                                           // un tour commence : on efface le précédent
    if (g->count == GHOST_MAX) return;                                     // plus de place
    if (g->count > 0 && t - g->pts[g->count - 1].t < GHOST_STEP) return;   // trop tôt depuis le dernier point
    g->pts[g->count] = (GhostPoint){ t, c->pos, c->heading };
    g->count++;
}

// Où est le fantôme au temps t ? false s'il n'y en a pas, ou s'il a fini son tour
bool ghost_at(const Ghost *g, float t, Vec2 *pos, float *heading)
{
    if (g->count < 2) return false;                              // pas de fantôme
    if (t > g->pts[g->count - 1].t + GHOST_STEP) return false;   // il a déjà fini son tour

    // 1. Les deux points qui entourent t : a juste avant, b juste après
    int i = 0;
    while (i + 2 < g->count && g->pts[i + 1].t <= t) i++;
    const GhostPoint *a = &g->pts[i];
    const GhostPoint *b = &g->pts[i + 1];

    // 2. Entre les deux : k va de 0 (sur a) à 1 (sur b)
    float k = (t - a->t) / (b->t - a->t);
    *pos     = vec2_add(a->pos, vec2_scale(vec2_sub(b->pos, a->pos), k));
    *heading = a->heading + (b->heading - a->heading) * k;
    return true;
}

// ============================================================
//  SAUVEGARDER
// ============================================================

// Écrit le fantôme dans un fichier. false si l'écriture a échoué
// Le fichier : une 1re ligne "temps nombre_de_points", puis une ligne "t x y orientation" par point
bool ghost_save(const Ghost *g, const char *path)
{
    FILE *f = fopen(path, "w");
    if (f == NULL) {
        fprintf(stderr, "Erreur : impossible d'écrire %s\n", path);
        return false;
    }
    fprintf(f, "%.9g %d\n", g->time, g->count);
    for (int i = 0; i < g->count; i++) {
        const GhostPoint *q = &g->pts[i];
        fprintf(f, "%.4f %.4f %.4f %.4f\n", q->t, q->pos.x, q->pos.y, q->heading);
    }
    return fclose(f) == 0;
}

// Lit un fantôme dans un fichier. Pas de fichier, ou fichier abîmé : pas de fantôme
void ghost_load(Ghost *g, const char *path)
{
    g->count = 0;                                // pas de fantôme, tant que tout n'est pas lu
    g->time  = 0.0f;
    FILE *f = fopen(path, "r");
    if (f == NULL) return;                       // pas encore de fantôme ici avec cette voiture

    float temps = 0.0f;
    int   n     = 0;
    bool  ok    = fscanf(f, "%f %d", &temps, &n) == 2 && temps > 0.0f && n >= 2 && n <= GHOST_MAX;
    for (int i = 0; ok && i < n; i++) {
        GhostPoint *q = &g->pts[i];
        ok = fscanf(f, "%f %f %f %f", &q->t, &q->pos.x, &q->pos.y, &q->heading) == 4;
        if (i > 0 && q->t <= g->pts[i - 1].t) ok = false;    // le temps doit avancer
    }
    fclose(f);

    if (!ok) {
        fprintf(stderr, "Erreur : %s est abîmé, fantôme ignoré\n", path);
        return;
    }
    g->count = n;                                // tout est bon : le fantôme existe
    g->time  = temps;
}
