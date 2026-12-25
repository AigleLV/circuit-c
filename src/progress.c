#include "progress.h"

// Distance entre pos et le point i de la ligne centrale, en m
static float dist_to(const Track *t, int i, Vec2 pos)
{
    return vec2_len(vec2_sub(pos, t->pts[i].pos));
}

// La distance depuis la ligne de départ : celle du point i, plus ce qui dépasse devant lui
static float project(const Track *t, int i, Vec2 pos)
{
    const TrackPoint *q = &t->pts[i];
    return q->s + vec2_dot(vec2_sub(pos, q->pos), q->tangent);
}

// Au départ : cherche le point le plus proche sur TOUT le circuit, et met le compteur à zéro
void progress_init(Progress *p, const Track *t, Vec2 pos)
{
    p->i = 0;
    for (int i = 1; i < t->count; i++) {
        if (dist_to(t, i, pos) < dist_to(t, p->i, pos)) p->i = i;
    }
    p->s     = project(t, p->i, pos);
    p->total = 0.0f;
}

// À chaque pas : suit la voiture le long de la ligne centrale, et ajoute ce qu'elle vient de parcourir
void progress_update(Progress *p, const Track *t, Vec2 pos)
{
    // 1. Le point le plus proche : on part du dernier, et on avance ou recule tant qu'on se rapproche
    int n = t->count;
    while (dist_to(t, (p->i + 1) % n, pos) < dist_to(t, p->i, pos)) p->i = (p->i + 1) % n;
    while (dist_to(t, (p->i - 1 + n) % n, pos) < dist_to(t, p->i, pos)) p->i = (p->i - 1 + n) % n;

    // 2. Ce qu'on vient de parcourir. À la ligne de départ, s saute d'un tour entier : on corrige
    float s  = project(t, p->i, pos);
    float ds = s - p->s;
    if (ds < -t->length / 2.0f) ds += t->length;      // ligne franchie dans le bon sens
    if (ds >  t->length / 2.0f) ds -= t->length;      // ligne franchie à l'envers

    p->s      = s;
    p->total += ds;
}