#include "rng.h"
#include <math.h>      // sqrtf, logf, cosf

// Choisit la graine, puis mélange un peu : deux graines voisines donnent des suites sans rapport
void rng_seed(Rng *r, uint32_t seed)
{
    r->state = seed * 2654435769u;               // écarte les petites graines (1, 2, 3…) les unes des autres
    if (r->state == 0) r->state = 1;             // 0 resterait bloqué à 0 pour toujours
    for (int i = 0; i < 10; i++) rng_next(r);
}

// Le nombre suivant (xorshift) : on mélange les 32 bits du nombre précédent, trois fois
uint32_t rng_next(Rng *r)
{
    uint32_t x = r->state;
    x ^= x << 13;
    x ^= x >> 17;
    x ^= x << 5;
    r->state = x;
    return x;
}

// Un nombre à virgule au hasard, entre min et max
float rng_float(Rng *r, float min, float max)
{
    float k = (rng_next(r) >> 8) / 16777216.0f;  // entre 0 et 1 : on garde 24 bits, puis on divise par 2^24
    return min + k * (max - min);
}

// Un nombre autour de 0, souvent petit et rarement grand (méthode de Box-Muller)
float rng_gauss(Rng *r)
{
    float u = 1.0f - rng_float(r, 0.0f, 1.0f);   // jamais 0, car logf(0) n'existe pas
    float v = rng_float(r, 0.0f, 1.0f);
    return sqrtf(-2.0f * logf(u)) * cosf(6.2831853f * v);
}



