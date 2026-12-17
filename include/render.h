#ifndef RENDER_H
#define RENDER_H

#include "car.h"
#include "skid.h"

void render_telemetry(const Car *c);
void render_skids(const Skids *s);

void render_hud(const Car *c, CarInput in);
void render_car(const Car *c);

void render_car_debug(const Car *c);

#endif
