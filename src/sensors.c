#include "sensors.h"
#include <math.h>

// Avance depuis pos dans la direction angle, jusqu'à sortir de la piste. Renvoie la distance, en m
static float cast_ray(const Terrain *t, Vec2 pos, float angle)
{
    Vec2 dir = vec2_from_angle(angle);
    for (float d = 0.0f; d < SENSOR_RANGE; d += SENSOR_STEP) {
        Vec2 p = vec2_add(pos, vec2_scale(dir, d));             // le point à d mètres
        if (!surface_on_track(terrain_at(t, p))) return d;      // sorti : on s'arrête là
    }
    return SENSOR_RANGE;                                        // rien trouvé jusqu'au bout
}

// L'angle du rayon i par rapport à la voiture : de -90° (gauche) à +90° (droite), 0 = tout droit
float sensors_ray_angle(int i)
{
    float k = (float)i / (SENSOR_RAYS - 1);                     // 0 pour le premier rayon, 1 pour le dernier
    return (k - 0.5f) * SENSOR_FOV;
}

// Ce que voit la voiture : la distance au bord de la piste dans chaque direction, entre 0 et 1
void sensors_rays(const World *w, const Car *c, float out[SENSOR_RAYS])
{
    for (int i = 0; i < SENSOR_RAYS; i++) {
        float d = cast_ray(&w->terrain, c->pos, c->heading + sensors_ray_angle(i));
        out[i] = d / SENSOR_RANGE;
    }
}

// Ramène v entre -1 et 1 : max devient 1, et ce qui dépasse est coupé
static float normalize(float v, float max)
{
    return fmaxf(-1.0f, fminf(1.0f, v / max));
}

// Les 13 entrées de l'IA : les 9 rayons, puis vitesse, glisse, rotation et angle avec la piste
void sensors_read(const World *w, const Car *c, const Progress *p, float out[SENSOR_COUNT])
{
    sensors_rays(w, c, out);                                  // cases 0 à 8

    Vec2  avant  = vec2_from_angle(c->heading);
    Vec2  droite = { -avant.y, avant.x };
    Vec2  piste  = w->track.pts[p->i].tangent;                // la direction de la piste, là où est la voiture
    float angle  = atan2f(vec2_dot(piste, droite), vec2_dot(piste, avant));   // > 0 : la piste part à droite

    out[SENSOR_RAYS]     = normalize(car_forward_speed(c), SENSOR_MAX_SPEED);
    out[SENSOR_RAYS + 1] = normalize(vec2_dot(c->vel, droite), SENSOR_MAX_SLIDE);      // glisse
    out[SENSOR_RAYS + 2] = normalize(c->yaw_rate, SENSOR_MAX_YAW);                     // rotation
    out[SENSOR_RAYS + 3] = normalize(angle, 3.14159265f);
}






