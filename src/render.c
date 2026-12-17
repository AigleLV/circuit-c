#include "raylib.h"
#include "render.h"

#define PIXELS_PER_METER 10.0f

static Vector2 to_screen(Vec2 p)
{
    return (Vector2){ p.x * PIXELS_PER_METER, p.y * PIXELS_PER_METER };
}

void render_hud(const Car *c, CarInput in)
{
    const int x = 15;      // marge à gauche
    const int h = 22;      // hauteur d'une ligne
    int y = 15;            // position de la ligne en cours

    DrawRectangle(5, 5, 280, 8 * h + 10, Fade(BLACK, 0.5f));   // fond semi-transparent

    DrawText(TextFormat("Vitesse  : %.0f km/h", car_forward_speed(c) * 3.6f), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Roues    : %+.1f deg", c->steer * RAD2DEG), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Rotation : %+.1f deg/s", c->yaw_rate * RAD2DEG), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Force    : %+.0f N", c->force), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Gaz %.0f  Frein %.0f  Volant %+.0f", in.throttle, in.brake, in.steer), x, y, 20, LIGHTGRAY);
    y += h;
    DrawText(TextFormat("Derive AV %+.1f  AR %+.1f deg", c->slip_front * RAD2DEG, c->slip_rear * RAD2DEG), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Poids AV %.0f  AR %.0f N", c->load_front, c->load_rear), x, y, 20, RAYWHITE);
    y += h;
    DrawFPS(x, y);
}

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

void render_car_debug(const Car *c)
{
    // Vecteur vitesse
    Vec2 dans_1s = vec2_add(c->pos, c->vel);
    DrawLineEx(to_screen(c->pos), to_screen(dans_1s), 4.0f, SKYBLUE);

    // Vecteur force
    Vec2 avant = vec2_from_angle(c->heading);

    // Multiplie le vecteur (avant) par un scalaire (c->force * c->params.mass)
    Vec2 b = vec2_scale(avant, c->force / c->params.mass);

    // Additionne deux vecteurs via une fonction dédiée
    Vec2 force = vec2_add(c->pos, b);

    DrawLineEx(to_screen(c->pos), to_screen(force), 2.0f, BLACK);

}
