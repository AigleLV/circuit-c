#include "ai.h"
#include <stdio.h>     // snprintf

// Un cerveau pour conduire : les 13 capteurs en entrée, 2 couches cachées, et 2 sorties. false si plus de mémoire
bool ai_create(NeuralNet *nn)
{
    const int tailles[] = { SENSOR_COUNT, AI_HIDDEN, AI_HIDDEN, AI_OUTPUTS };
    return nn_create(nn, 4, tailles);
}

// Écrit dans buf le fichier du champion de ce circuit avec cette voiture : "brains/Ovale_GT.bin"
void ai_path(char *buf, int size, const char *circuit, const char *voiture)
{
    snprintf(buf, size, "%s/%s_%s.bin", AI_DIR, circuit, voiture);
}


// Remplace nn par le cerveau du fichier. false, et nn inchangé, si le fichier ne va pas
bool ai_load(NeuralNet *nn, const char *path)
{
    NeuralNet lu;
    if (!nn_load(&lu, path)) return false;
    if (lu.sizes[0] != SENSOR_COUNT || lu.sizes[lu.n_layers - 1] != AI_OUTPUTS) {   // pas un cerveau pour cette voiture
        nn_free(&lu);
        return false;
    }
    nn_free(nn);                                 // l'ancien cerveau : sa mémoire est rendue…
    *nn = lu;                                    // … et le nouveau prend sa place
    return true;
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