#ifndef SENSORS_H
#define SENSORS_H

#include "world.h"
#include "car.h"
#include "progress.h"

#define SENSOR_RAYS  9             // nombre de rayons
#define SENSOR_FOV   3.14159265f   // ouverture de l'éventail : 180°, en rad
#define SENSOR_RANGE 100.0f        // portée d'un rayon, m
#define SENSOR_STEP  0.5f          // on avance de 0,5 m à la fois (une case du terrain)
#define SENSOR_COUNT (SENSOR_RAYS + 4)   // tout ce que reçoit l'IA : 9 rayons + 4 nombres = 13
#define SENSOR_MAX_SPEED 100.0f          // ces valeurs deviennent 1 : vitesse, m/s
#define SENSOR_MAX_SLIDE 20.0f           // vitesse de glisse sur le côté, m/s
#define SENSOR_MAX_YAW   3.0f            // vitesse de rotation, rad/s

float sensors_ray_angle(int i);                                             // angle du rayon i par rapport à la voiture, rad
void  sensors_rays(const World *w, const Car *c, float out[SENSOR_RAYS]);   // 0 = bord tout près, 1 = rien avant SENSOR_RANGE
void  sensors_read(const World *w, const Car *c, const Progress *p, float out[SENSOR_COUNT]);   // les 13 entrées de l'IA, entre -1 et 1

#endif