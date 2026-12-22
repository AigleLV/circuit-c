#include "skid.h"

// Efface toutes les traces de pneus
void skids_init(Skids *s)
{
    s->next  = 0;
    s->count = 0;
    for (int i = 0; i < 4; i++) {
        s->last[i] = (Vec2){ 0.0f, 0.0f };
        s->was_sliding[i] = false;
    }
}

// Ajoute un bout de trace sous chaque roue qui glisse (à appeler à chaque image)
void skids_update(Skids *s, const Car *c)
{
    Vec2 roues[4];
    car_wheels(c, roues);

    for (int i = 0; i < 4; i++) {
        bool glisse = (i < 2) ? c->sliding_front : c->sliding_rear;                // roues 0-1 : avant, roues 2-3 : arrière

        if (glisse && s->was_sliding[i]) {
            s->seg[s->next] = (SkidSegment){ s->last[i], roues[i] };
            s->next = (s->next + 1) % SKID_MAX;
            if (s->count < SKID_MAX) s->count++;
        }
        s->last[i] = roues[i];
        s->was_sliding[i] = glisse;
    }
}
