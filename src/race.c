#include <math.h>
#include <stdio.h>
#include "race.h"

void race_init(Race *r, const Track *t, const Car *car)
{
    *r = (Race){ 0 };                     // tout à zéro : chronos, tours, compteurs
    r->valid    = true;
    r->prev_pos = car->pos;

    // Les portes, régulièrement espacées le long de la piste
    int n = (int) (t->length / RACE_CP_SPACING);                                          // la longueur divisée par l'espacement
    if (n < 3)           n = 3;
    if (n > RACE_MAX_CP) n = RACE_MAX_CP;
    int i = 0;
    for (int k = 0; k < n; k++) {
        float s = k * (t->length / n);                                    // où doit tomber la porte k, en mètres
        while (i < t->count - 1 && t->pts[i].s < s) i++; // avancer tant que le point i est avant s
        r->cp[k] = i;
    }
    r->cp_count = n;
}

// La voiture est-elle passée de derrière à devant la porte g (entre a et b), dans sa largeur ?
static bool crosses(const TrackPoint *g, float demi, Vec2 a, Vec2 b)
{
    float da = vec2_dot(vec2_sub(a, g->pos), g->tangent);   // < 0 : a est avant la porte
    float db = vec2_dot(vec2_sub(b, g->pos), g->tangent);   // >= 0 : b est après
    if (!( da < 0 && db >= 0 )) return false;               // pas franchie (ou à contresens)
    float k = da / (da - db);                               // où on coupe la ligne : 0 = en a, 1 = en b
    Vec2  p = vec2_add(a, vec2_scale(vec2_sub(b, a), k));   // le point de passage
    return fabsf(vec2_dot(vec2_sub(p, g->pos), g->normal)) <= demi; // dans la largeur de la porte ?
}

static bool on_track(Surface s)
{
    return s == SURF_ASPHALT || s == SURF_CURB;           // l'asphalte ou un vibreur
}

bool race_update(Race *r, const Track *t, const Terrain *ter, const Car *car, float dt)
{
    bool fini = false;
    if (r->started) r->lap_time += dt;                          // le chrono avance

    // 1. Tour invalide si les 4 roues sont hors de la piste en même temps
    Vec2 roues[4];
    car_wheels(car, roues);
    int dehors = 0;
    for (int i = 0; i < 4; i++) {
        if (!on_track(terrain_at(ter, roues[i]))) dehors++;
    }
    if (dehors == 4) r->valid = false;

    // 2. On ne regarde que la PROCHAINE porte : impossible d'en sauter une
    const TrackPoint *g = &t->pts[r->cp[r->next]];
    if (crosses(g, t->width / 2.0f + RACE_GATE_MARGIN, r->prev_pos, car->pos)) {
        if (r->next == 0) {                       // la ligne d'arrivée
            if (r->started) {                     // fin d'un tour
                r->last_lap   = r->lap_time;
                r->last_valid = r->valid;
                if (r->valid && (r->best_lap == 0.0f || r->lap_time < r->best_lap)) {      // valide, et meilleur que le record (ou 1er record)
                    r->best_lap = r->lap_time;
                }
                r->laps++;
                fini = true;
            }
            r->started  = true;                   // départ, ou début du tour suivant
            r->lap_time = 0.0f;
            r->valid    = true;
        }
        r->next = (r->next + 1) % r->cp_count;                        // la porte suivante (après la dernière : la 0)
    }
    r->prev_pos = car->pos;
    return fini;
}

void format_time(float t, char *buf, int size)
{
    int ms = (int)(t * 1000.0f + 0.5f);          // en millisecondes, arrondi
    snprintf(buf, size, "%d:%02d.%03d", ms / 60000, (ms / 1000) % 60, ms % 1000);
}