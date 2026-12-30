#include <stdio.h>
#include "eval.h"
#include "race.h"

// Fait conduire ce cerveau tout seul sur ce circuit pendant EVAL_TIME secondes
Exam eval_drive(const NeuralNet *nn, const World *w, const CarParams *voiture)
{
    // 1. La voiture sur la grille, compteurs à zéro
    Car c;
    world_place(w, &c);
    c.params = *voiture;                                      // APRÈS world_place, qui remet les réglages par défaut
    Progress p;
    progress_init(&p, &w->track, c.pos);
    Race r;
    race_init(&r, &w->track, &c);

    // 2. La course : le cerveau décide, la voiture bouge, on compte
    Exam x = { 0 };
    int pas = (int)(EVAL_TIME / WORLD_DT);
    for (int i = 0; i < pas; i++) {
        world_step(w, &c, ai_drive(nn, w, &c, &p));      // les commandes viennent du cerveau
        progress_update(&p, &w->track, c.pos);
        race_update(&r, &w->track, &w->terrain, &c, WORLD_DT);
        if (!surface_on_track(terrain_at(&w->terrain, c.pos))) x.off += WORLD_DT;     // hors de la piste
    }

    // 3. Les résultats
    x.total = p.total;
    x.laps  = r.laps;
    x.best  = r.best_lap;
    return x;
}

// Fait passer un cerveau sur tous les circuits, et affiche le tableau. 0 si tout va bien, 1 sinon
int eval_run(const char *cerveau, const char *voiture, const char *const circuits[], int n)
{
    // 1. Le cerveau, et les réglages de la voiture
    NeuralNet nn = { 0 };
    Car modele;
    car_init(&modele, (Vec2){ 0.0f, 0.0f }, 0.0f);
    if (!car_params_load(&modele.params, voiture)) return 1;
    if (!ai_load(&nn, cerveau)) {
        fprintf(stderr, "Erreur : pas de cerveau dans %s\n", cerveau);
        return 1;
    }

    // 2. Un examen par circuit
    printf("%s avec la voiture %s, %.0f s par circuit\n", cerveau, modele.params.name, EVAL_TIME);
    int reussis = 0;
    for (int i = 0; i < n; i++) {
        World w;
        if (!world_load(&w, circuits[i])) continue;      // le message d'erreur est déjà affiché
        Exam x  = eval_drive(&nn, &w, &modele.params);
        bool ok = x.best > 0.0f && x.off < 1.0f;         // réussi : au moins un tour valide, et moins d'1 s hors piste
        if (ok) reussis++;
        printf("%-12s %6.0f m  %3d tours  meilleur %7.3f s  hors piste %5.1f s  %s\n",
               w.track.name, x.total, x.laps, x.best, x.off, ok ? "OK" : "raté");
        world_free(&w);                                  // rendre la mémoire de ce circuit
    }
    printf("Circuits réussis : %d sur %d\n", reussis, n);

    nn_free(&nn);
    return 0;
}