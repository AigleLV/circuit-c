#include "skid.h"

#define TRACK 1.6f   // écart entre la roue gauche et la roue droite, m

// Position des 4 roues : 0 = AV gauche, 1 = AV droite, 2 = AR gauche, 3 = AR droite
static void wheel_positions(const Car *c, Vec2 out[4])
{
    Vec2 avant  = vec2_from_angle(c->heading);
    Vec2 droite = { -avant.y, avant.x };
    Vec2 essieu_av = vec2_add(c->pos, vec2_scale(avant, c->params.cg_to_front));
    Vec2 essieu_ar = vec2_sub(c->pos, vec2_scale(avant, c->params.cg_to_rear));
    Vec2 demi_voie = vec2_scale(droite, TRACK / 2.0f);

    out[0] = vec2_sub(essieu_av, demi_voie);
    out[1] = vec2_add(essieu_av, demi_voie);
    out[2] = vec2_sub(essieu_ar, demi_voie);
    out[3] = vec2_add(essieu_ar, demi_voie);
}

void skids_init(Skids *s)
{
    s->next  = 0;
    s->count = 0;
    for (int i = 0; i < 4; i++) {
        s->last[i] = (Vec2){ 0.0f, 0.0f };
        s->was_sliding[i] = false;
    }
}

void skids_update(Skids *s, const Car *c)
{
    Vec2 roues[4];
    wheel_positions(c, roues);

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