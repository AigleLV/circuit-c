#include <math.h>
#include "car.h"

void car_init(Car *c, Vec2 pos, float heading)
{
    c->pos = pos;
    c->heading = heading;
    c->vel = (Vec2){ 0.0f, 0.0f };
    c->yaw_rate = 0.0f;
    c->steer = 0.0f;
    c->force = 0.0f;

    // Caractéristiques de la voiture
    c->params.mass = 1200.0f;
    c->params.cg_to_front = 1.2f;
    c->params.cg_to_rear = 1.4f;
    c->params.max_steer = 0.6f;
    c->params.steer_speed = 2.5f;
    c->params.steer_ref_speed = 8.0f;
    c->params.engine_force = 9000.0f;
    c->params.brake_force = 12000.0f;
    c->params.reverse_force = 4000.0f;
    c->params.max_reverse = 5.0f;
    c->params.drag = 3.1f;
    c->params.rolling = 1200.0f;
}

float car_forward_speed(const Car *c)
{
    return vec2_dot(c->vel, vec2_from_angle(c->heading));
}

void car_update(Car *c, CarInput in, float dt)
{
    const CarParams *p = &c->params;   // raccourci : p->mass au lieu de c->params.mass

    // ---- 1. Repère local ----
    Vec2  avant  = vec2_from_angle(c->heading);
    float v_long = vec2_dot(c->vel, avant);

    // ---- 2. Volant progressif ----
    float rapport      = fabsf(v_long) / p->steer_ref_speed;
    float braquage_max = p->max_steer / (1.0f + rapport * rapport);
    float cible        = in.steer * braquage_max;
    float ecart        = cible - c->steer;
    float pas_max      = p->steer_speed * dt;
    if (ecart >  pas_max) ecart =  pas_max;
    if (ecart < -pas_max) ecart = -pas_max;
    c->steer += ecart;

    // ---- 3. Forces (en newtons) ----
    float F = in.throttle * p->engine_force;
    if (in.brake > 0.0f && v_long > 0.5f) F -= in.brake * p->brake_force;     // freiner
    else if (in.brake > 0.0f)             F -= in.brake * p->reverse_force;   // marche arrière
    F -= p->drag * v_long * fabsf(v_long);                                    // air
    if (v_long > 0.0f) F -= p->rolling;                                       // roulement
    if (v_long < 0.0f) F += p->rolling;
    c->force = F;

    // ---- 4. Nouvelle vitesse ----
    float ancienne = v_long;
    v_long += F / p->mass * dt;
    bool lache           = (in.throttle == 0.0f && in.brake == 0.0f);
    bool change_de_signe = (ancienne > 0.0f && v_long < 0.0f) || (ancienne < 0.0f && v_long > 0.0f);
    if (lache && change_de_signe) v_long = 0.0f;
    if (v_long < -p->max_reverse) v_long = -p->max_reverse;

    // ---- 5. Rotation (modèle bicyclette) ----
    float empattement = p->cg_to_front + p->cg_to_rear;
    c->yaw_rate = v_long * tanf(c->steer) / empattement;
    c->heading += c->yaw_rate * dt;

    // ---- 6. Adhérence parfaite ----
    c->vel = vec2_scale(vec2_from_angle(c->heading), v_long);

    // ---- 7. Position ----
    c->pos = vec2_add(c->pos, vec2_scale(c->vel, dt));
}
