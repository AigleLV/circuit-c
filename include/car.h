#ifndef CAR_H
#define CAR_H

#include <stdbool.h>
#include "vec2.h"

// Dimensions de la voiture (mètres)
#define CAR_LENGTH 4.5f
#define CAR_WIDTH  1.9f
#define CAR_TRACK  1.6f   // voie : écart entre la roue gauche et la roue droite, m

// Ce que le pilote demande (clavier aujourd'hui, IA plus tard)
typedef struct {
    float throttle;   // accélérateur : 0..1
    float brake;      // frein        : 0..1
    float steer;      // direction    : -1 (gauche) .. +1 (droite)
    bool  handbrake;  // inutilisé pour l'instant (étape 3)
} CarInput;

typedef struct {
    char  name[32];         // nom de la voiture
    int   color[3];         // couleur de la carrosserie : rouge, vert, bleu (0 à 255)
    int   stripe[3];        // couleur de la bande
    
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
    float inertia;          // moment d'inertie (la « masse » pour tourner), kg·m²
    float cornering_front;  // rigidité de dérive des pneus avant, N/rad
    float cornering_rear;   // rigidité de dérive des pneus arrière, N/rad
    float grip_front;       // adhérence μ des pneus avant (1 = asphalte sec)
    float grip_rear;        // adhérence μ des pneus arrière (un peu plus : pneus plus larges)
    float cg_height;        // hauteur du centre de gravité, m
    float drive_rear;       // part du moteur envoyée à l'arrière (0 = traction, 1 = propulsion)
    float handbrake_grip;   // adhérence d'un pneu bloqué, en fraction de μ    
    float turn_reserve;     // volant à fond : part du pneu que les pédales ne peuvent pas prendre (0 à 1)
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
    float slip_front;   // angle de dérive avant, rad (pour l'affichage)
    float slip_rear;    // angle de dérive arrière, rad (pour l'affichage)
    float accel;        // accélération longitudinale au pas précédent, m/s²
    float load_front;   // poids sur l'essieu avant, N (pour l'affichage)
    float load_rear;    // poids sur l'essieu arrière, N (pour l'affichage)
    float fx_front, fy_front;   // forces du pneu avant (vers l'avant, vers la droite), N
    float fx_rear,  fy_rear;    // forces du pneu arrière, N
    bool  sliding_front;        // le pneu avant glisse-t-il ? (pour les traces)
    bool  sliding_rear;    
    float ground_grip_front;    // adhérence du sol sous l'essieu avant (1 = asphalte)
    float ground_grip_rear;     // adhérence du sol sous l'essieu arrière
    float ground_resist;        // résistance du sol, N par m/s de vitesse
} Car;

void  car_init(Car *c, Vec2 pos, float heading);
bool  car_params_load(CarParams *p, const char *path);   // lit une voiture ; false (et p inchangé) si erreur
void  car_update(Car *c, CarInput in, float dt);
float car_forward_speed(const Car *c);   // vitesse vers l'avant (négative en marche arrière), m/s
void  car_wheels(const Car *c, Vec2 out[4]);   // 0 = AV gauche, 1 = AV droite, 2 = AR gauche, 3 = AR droite
void  car_corners(const Car *c, Vec2 out[4]);  // les 4 coins de la carrosserie, même ordre

#endif