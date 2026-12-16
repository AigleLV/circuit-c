#include "car.h"

#define CAR_ACCEL        8.0f    // m/s²  (0 à 100 km/h en ~3,5 s)
#define CAR_BRAKE       15.0f    // m/s²
#define CAR_FRICTION     2.0f    // m/s²  perdus quand on lâche tout
#define CAR_MAX_SPEED   40.0f    // m/s   (144 km/h)
#define CAR_MAX_REVERSE  5.0f    // m/s
#define CAR_TURN_SPEED   2.5f    // rad/s à pleine vitesse

void car_init(Car *c, Vec2 pos, float heading)
{
    c->pos = pos;
    c->heading = heading;
    c->speed = 0.0f;
}

void car_update(Car *c, CarInput in, float dt)
{
    // 1. Accélérateur : la vitesse augmente de CAR_ACCEL × throttle × dt
    c->speed += CAR_ACCEL * in.throttle * dt;

    // 2. Frein : la vitesse diminue de CAR_BRAKE × brake × dt
    //    (elle peut devenir négative : c'est la marche arrière)
    c->speed -= CAR_BRAKE * in.brake * dt;


    // 3. Ni gaz ni frein : le frottement ramène la vitesse vers 0
    //    ATTENTION à ne pas dépasser 0, sinon la voiture oscille avant/arrière
    if (in.throttle == 0.0f && in.brake == 0.0f){
        if (c->speed > 0.0f) {
            c->speed -= CAR_FRICTION * dt;
            if (c->speed < 0.0f) c->speed = 0.0f;
        }
        else if (c->speed < 0.0f) {
            c->speed += CAR_FRICTION * dt;
            if (c->speed > 0.0f) c->speed = 0.0f;
        }
    }
    
    // 4. Limiter la vitesse entre -CAR_MAX_REVERSE et CAR_MAX_SPEED
    if (c->speed > CAR_MAX_SPEED) c->speed = CAR_MAX_SPEED;
    if (c->speed <(-CAR_MAX_REVERSE)) c->speed = -CAR_MAX_REVERSE;    

    // 5. Tourner : proportionnel à la vitesse
    c->heading += in.steer * CAR_TURN_SPEED * (c->speed / CAR_MAX_SPEED) * dt;

    // 6. Avancer dans la direction où pointe la voiture
    Vec2 direction = vec2_from_angle(c->heading);
    c->pos = vec2_add(c->pos, vec2_scale(direction, c->speed * dt));
}