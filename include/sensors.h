#ifndef SENSORS_H
#define SENSORS_H

#include "world.h"
#include "car.h"

#define SENSOR_RAYS  9             // nombre de rayons
#define SENSOR_FOV   3.14159265f   // ouverture de l'éventail : 180°, en rad
#define SENSOR_RANGE 100.0f        // portée d'un rayon, m
#define SENSOR_STEP  0.5f          // on avance de 0,5 m à la fois (une case du terrain)

float sensors_ray_angle(int i);                                             // angle du rayon i par rapport à la voiture, rad
void  sensors_rays(const World *w, const Car *c, float out[SENSOR_RAYS]);   // 0 = bord tout près, 1 = rien avant SENSOR_RANGE

#endif