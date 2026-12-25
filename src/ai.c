#include "ai.h"

// Un cerveau pour conduire : les 13 capteurs en entrée, 2 couches cachées, et 2 sorties. false si plus de mémoire
bool ai_create(NeuralNet *nn)
{
    const int tailles[] = { SENSOR_COUNT, AI_HIDDEN, AI_HIDDEN, AI_OUTPUTS };
    return nn_create(nn, 4, tailles);
}

// Le cerveau regarde la piste et décide : volant, gaz ou frein
CarInput ai_drive(const NeuralNet *nn, const World *w, const Car *c, const Progress *p)
{
    float in[SENSOR_COUNT];
    float out[AI_OUTPUTS];
    sensors_read(w, c, p, in);                   // 1. ce que voit la voiture
    nn_forward(nn, in, out);                     // 2. le réseau réfléchit

    CarInput cmd = { 0 };                        // 3. ses 2 sorties deviennent des commandes
    cmd.steer = out[0];
    if (out[1] > 0.0f) cmd.throttle = out[1];    // positif : les gaz
    else               cmd.brake    = -out[1];   // négatif : le frein
    return cmd;
}