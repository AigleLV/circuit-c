#include <math.h>
#include "vec2.h"

Vec2 vec2_add(Vec2 a, Vec2 b)
{
    return (Vec2){ a.x + b.x, a.y + b.y };
}

Vec2  vec2_sub(Vec2 a, Vec2 b)
{
    return (Vec2){a.x - b.x, a.y - b.y};
}

Vec2  vec2_scale(Vec2 v, float k)
{
    return (Vec2){v.x * k, v.y * k};
}

float vec2_dot(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

float vec2_len(Vec2 v)
{
    return sqrtf(vec2_dot(v, v));
}

Vec2  vec2_normalize(Vec2 v)
{
    float longueur = vec2_len(v);
    if (longueur == 0) return (Vec2) {0, 0};
    else return (Vec2) {v.x/longueur, v.y/longueur};
}

Vec2 vec2_rotate(Vec2 v, float angle)
{
    float c = cosf(angle);
    float s = sinf(angle);
    return (Vec2){ v.x * c - v.y * s, v.x * s + v.y * c };
}

Vec2 vec2_from_angle(float angle)
{
    return (Vec2){ cosf(angle), sinf(angle) };
}

