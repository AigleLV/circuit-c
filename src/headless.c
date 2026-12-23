#include <math.h>
#include <stdio.h>
#include <time.h>      // clock
#include "headless.h"
#include "world.h"

#define NB_CARS  200     // voitures simulées
#define DUREE    60.0f   // secondes de course pour chacune

// Un faux pilote : il tourne en rond, sans regarder la piste. Chaque voiture k accélère un peu différemment
static CarInput fake_driver(int k, float t)
{
    CarInput in = { 0 };
    in.throttle = 0.3f + 0.002f * k;
    in.steer    = 0.7f + 0.3f * sinf(t);            // toujours à droite, plus ou moins fort
    return in;
}

// Fait rouler la voiture k toute seule pendant DUREE secondes, et renvoie son état à la fin
static Car simulate(const World *w, const CarParams *params, int k)
{
    Car c;
    world_place(w, &c);
    c.params = *params;                                 // APRÈS world_place, qui remet les réglages par défaut
    int pas = (int)(DUREE / WORLD_DT);
    for (int i = 0; i < pas; i++) {
        world_step(w, &c, fake_driver(k, i * WORLD_DT));
    }
    return c;
}

// Les deux voitures sont-elles exactement au même endroit, dans le même état ?
static bool same_state(const Car *a, const Car *b)
{
    return a->pos.x == b->pos.x && a->pos.y == b->pos.y && a->heading == b->heading
        && a->vel.x == b->vel.x && a->vel.y == b->vel.y && a->yaw_rate == b->yaw_rate;
}

// Simule NB_CARS voitures sans fenêtre, mesure la vitesse, et vérifie le déterminisme
int headless_run(const char *circuit, const char *voiture)
{
    static Car cars[NB_CARS];                       // static : gros tableau, hors de la pile
    World w;
    if (!world_load(&w, circuit)) return 1;

    // 1. Les réglages de la voiture, lus une seule fois
    Car modele;
    world_place(&w, &modele);
    if (!car_params_load(&modele.params, voiture)) {
        world_free(&w);                                        // ce qui est chargé doit être libéré
        return 1;
    }

    // 2. Toutes les voitures, en mesurant le temps de calcul
    clock_t debut = clock();
    for (int k = 0; k < NB_CARS; k++) cars[k] = simulate(&w, &modele.params, k);
    double calcul = (double)(clock() - debut) / CLOCKS_PER_SEC;        // en secondes

    double simule = (double)NB_CARS * DUREE;                         // secondes de course simulées
    printf("%s, %s : %d voitures pendant %.0f s\n", w.track.name, modele.params.name, NB_CARS, DUREE);
    printf("Calcul : %.0f ms, soit %.2f ms par voiture\n", calcul * 1000.0, calcul * 1000.0 / NB_CARS);
    printf("%.1f millions de pas par seconde, %.0f fois plus vite que le temps réel\n",
           simule / WORLD_DT / calcul / 1e6, simule / calcul);

    // 3. Déterminisme : la voiture 0, simulée une 2e fois, doit finir EXACTEMENT au même endroit
    Car  encore = simulate(&w, &modele.params, 0);
    bool pareil = same_state(&encore, &cars[0]);
    printf("Déterminisme : %s\n", pareil ? "OK" : "ERREUR, deux résultats différents");

    world_free(&w);
    return pareil ? 0 : 1;
}