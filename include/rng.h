#ifndef RNG_H
#define RNG_H

#include <stdint.h>    // uint32_t

// Un générateur de nombres au hasard. Même graine = toujours la même suite de nombres
typedef struct {
    uint32_t state;    // le dernier nombre tiré (jamais 0)
} Rng;

void     rng_seed(Rng *r, uint32_t seed);               // choisit la graine
uint32_t rng_next(Rng *r);                              // un entier au hasard, sur 32 bits
float    rng_float(Rng *r, float min, float max);       // un nombre au hasard entre min et max
float    rng_gauss(Rng *r);                             // un nombre autour de 0 : souvent petit, rarement grand

#endif