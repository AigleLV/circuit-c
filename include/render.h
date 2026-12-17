#ifndef RENDER_H
#define RENDER_H

#include "car.h"

void render_hud(const Car *c, CarInput in);
void render_car(const Car *c);

void render_car_debug(const Car *c);

#endif
