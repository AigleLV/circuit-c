#include "ghost.h"

void ghost_record(Ghost *g, float t, const Car *c)
{
    if (t == 0.0f) g->count = 0;                                           // un tour commence : on efface le précédent
    if (g->count == GHOST_MAX) return;                                     // plus de place
    if (g->count > 0 && t - g->pts[g->count - 1].t < GHOST_STEP) return;   // trop tôt depuis le dernier point
    g->pts[g->count] = (GhostPoint){ t, c->pos, c->heading };
    g->count++;
}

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