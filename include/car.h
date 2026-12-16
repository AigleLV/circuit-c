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

typedef struct {
    float mass;             // kg
    float cg_to_front;      // centre de gravité → essieu avant, m
    float cg_to_rear;       // centre de gravité → essieu arrière, m
    float max_steer;        // braquage max des roues, rad
    float steer_speed;      // vitesse à laquelle les roues tournent, rad/s
    float steer_ref_speed;  // à cette vitesse, le braquage max est divisé par 2, m/s
    float engine_force;     // force du moteur, N
    float brake_force;      // force des freins, N
    float reverse_force;    // force en marche arrière, N
    float max_reverse;      // vitesse max en marche arrière, m/s
    float drag;             // coefficient de résistance de l'air
    float rolling;          // résistance au roulement, N
} CarParams;

// L'état de la voiture
typedef struct {
    CarParams params;   // caractéristiques (ne changent pas en roulant)
    Vec2  pos;          // position du centre, m
    float heading;      // orientation, rad
    Vec2  vel;          // vitesse dans le repère du monde, m/s
    float yaw_rate;     // vitesse de rotation, rad/s
    float steer;        // angle réel des roues avant, rad
    float force;        // dernière force calculée, N (pour l'affichage)
} Car;

void  car_init(Car *c, Vec2 pos, float heading);
void  car_update(Car *c, CarInput in, float dt);
float car_forward_speed(const Car *c);   // vitesse vers l'avant (négative en marche arrière), m/s

#endif