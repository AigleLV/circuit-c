#ifndef RENDER_H
#define RENDER_H

#include "car.h"
#include "skid.h"
#include "track.h"

void render_begin_world(const Car *suivie, float zoom);   // la caméra suit la voiture
void render_end_world(void);
void render_track(const Track *t);

void render_telemetry(const Car *c);
void render_skids(const Skids *s);

void render_hud(const Car *c, CarInput in);
void render_car(const Car *c);

void render_car_debug(const Car *c);
void render_track_debug(const Track *t);

#endif
