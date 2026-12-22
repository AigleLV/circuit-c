#include <math.h>
#include "vec2.h"

// Additionne deux vecteurs
Vec2 vec2_add(Vec2 a, Vec2 b)
{
    return (Vec2){ a.x + b.x, a.y + b.y };
}

// a - b : le vecteur qui va de b vers a
Vec2  vec2_sub(Vec2 a, Vec2 b)
{
    return (Vec2){a.x - b.x, a.y - b.y};
}

// Multiplie un vecteur par un nombre : change sa longueur, pas sa direction
Vec2  vec2_scale(Vec2 v, float k)
{
    return (Vec2){v.x * k, v.y * k};
}

// Produit scalaire : quelle part de a va dans la direction de b (0 = perpendiculaires)
float vec2_dot(Vec2 a, Vec2 b)
{
    return a.x * b.x + a.y * b.y;
}

// La longueur du vecteur
float vec2_len(Vec2 v)
{
    return sqrtf(vec2_dot(v, v));
}

// Le même vecteur, avec une longueur de 1 (seulement la direction)
Vec2  vec2_normalize(Vec2 v)
{
    float longueur = vec2_len(v);
    if (longueur == 0) return (Vec2) {0, 0};
    else return (Vec2) {v.x/longueur, v.y/longueur};
}

// Tourne le vecteur de angle radians (positif = vers la droite à l'écran)
Vec2 vec2_rotate(Vec2 v, float angle)
{
    float c = cosf(angle);
    float s = sinf(angle);
    return (Vec2){ v.x * c - v.y * s, v.x * s + v.y * c };
}

// Le vecteur de longueur 1 qui pointe dans la direction angle
Vec2 vec2_from_angle(float angle)
{
    return (Vec2){ cosf(angle), sinf(angle) };
}
