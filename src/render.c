#include "raylib.h"
#include "render.h"

#define PIXELS_PER_METER 10.0f

void render_car(const Car *c)
{
    Rectangle rect = {
        c->pos.x * PIXELS_PER_METER,      // où placer le pivot à l'écran
        c->pos.y * PIXELS_PER_METER,
        CAR_LENGTH * PIXELS_PER_METER,    // longueur (le long de x quand heading = 0)
        CAR_WIDTH  * PIXELS_PER_METER     // largeur
    };
    Vector2 origin = { rect.width / 2.0f, rect.height / 2.0f };   // pivot = centre

    DrawRectanglePro(rect, origin, c->heading * RAD2DEG, RED);
}