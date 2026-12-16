#ifndef CAR_H
#define CAR_H

#include <stdbool.h>
#include "vec2.h"

// Dimensions de la voiture (mètres)
#define CAR_LENGTH 4.5f
#define CAR_WIDTH  1.9f

// Ce que le pilote demande (clavier aujourd'hui, IA plus tard)
typedef struct {
    float throttle;   // accélérateur : 0..1
    float brake;      // frein        : 0..1
    float steer;      // direction    : -1 (gauche) .. +1 (droite)
    bool  handbrake;  // inutilisé pour l'instant (étape 3)
} CarInput;

// L'état de la voiture
typedef struct {
    Vec2  pos;      // position du centre, en mètres
    float heading;  // orientation, en radians (0 = vers la droite)
    float speed;    // vitesse, en m/s (négative = marche arrière)
} Car;

void car_init(Car *c, Vec2 pos, float heading);
void car_update(Car *c, CarInput in, float dt);

#endif