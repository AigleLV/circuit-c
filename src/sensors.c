#include "sensors.h"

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




