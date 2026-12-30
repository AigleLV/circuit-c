#include "raylib.h"
#include "mode_train.h"
#include "render.h"

#define NB_VITESSES 3
#define TEMPS_IMAGE 0.014      // au maximum, on calcule pendant 14 ms par image (une image dure 16,7 ms)

static const char *NOMS_VITESSES[NB_VITESSES] = { "x1", "x10", "max" };

// ============================================================
//  L'ENTRAÎNEMENT
// ============================================================

// Charge le circuit et crée la population, prête à partir. false si erreur
bool training_start(Training *t, const char *circuit, const char *voiture)
{
    if (!world_load(&t->world, circuit)) return false;
    if (!evo_create(&t->evo, voiture, EVO_SEED)) {
        world_free(&t->world);
        return false;
    }
    render_terrain_init(&t->world.terrain, &t->world.track);
    evo_start(&t->evo, &t->world);

    t->vitesse     = 0;
    t->accumulator = 0.0f;
    t->scores      = (History){ 0 };                     // aucune génération finie
    t->courbe      = true;
    MakeDirectory(LOG_DIR);
    t->suivre      = false;
    t->sauve       = false;
    return true;
}

// Un pas de course. Si la génération est finie : on note ses scores, et la suivante part
static void training_step(Training *t)
{
    if (evo_step(&t->evo, &t->world)) return;            // la génération roule encore

    history_add(&t->scores, evo_best(&t->evo)->fitness, evo_mean(&t->evo));   // pour la courbe : le meilleur score, puis la moyenne
    history_log(&t->evo, t->world.track.name);           // pour le journal
    t->sauve = false;                                    // un nouveau champion, pas encore sauvegardé
    evo_next(&t->evo);                                   // fabriquer la génération suivante
    evo_start(&t->evo, &t->world);                       // la mettre au départ
}

// Une image : les touches, puis autant de pas de course que la vitesse le demande
void training_update(Training *t)
{
    // 1. Les touches
    if (IsKeyPressed(KEY_SPACE)) t->vitesse = (t->vitesse + 1) % NB_VITESSES;    // 0, 1, 2, 0, 1, 2…
    if (IsKeyPressed(KEY_C))     t->suivre  = !t->suivre;                        // l'inverse de ce que c'était
    if (IsKeyPressed(KEY_TAB))   t->courbe  = !t->courbe;                        // TAB : montrer ou cacher la courbe
    if (IsKeyPressed(KEY_S) && t->evo.generation > 1) {  // S : sauvegarder le champion
        char path[128];
        ai_path(path, sizeof path, t->world.track.name, t->evo.params.name);
        MakeDirectory(AI_DIR);
        t->sauve = nn_save(&t->evo.pop[0].nn, path);     // case 0 : le meilleur de la génération précédente
    }

    // 2. Vitesse max : on calcule sans s'arrêter, presque jusqu'à l'image suivante
    if (t->vitesse == 2) {
        double fin = GetTime() + TEMPS_IMAGE;
        while (GetTime() < fin) training_step(t);
        return;
    }

    // 3. x1 ou x10 : le temps de l'image, multiplié par 1 ou par 10
    float dt = GetFrameTime();
    if (dt > 0.1f) dt = 0.1f;                            // image très lente : on ne rattrape pas tout
    t->accumulator += dt * (t->vitesse == 1 ? 10.0f : 1.0f);
    while (t->accumulator >= WORLD_DT) {
        training_step(t);
        t->accumulator -= WORLD_DT;
    }
}

// Dessine le circuit, les voitures qui roulent encore, la meilleure en doré, puis le panneau
void training_draw(const Training *t)
{
    const Agent *best = evo_best(&t->evo);
    ClearBackground(DARKGREEN);
    if (t->suivre) render_begin_world(&best->car, 1.0f);
    else           render_begin_overview(&t->world.terrain);
        render_terrain();
        for (int i = 0; i < EVO_POP; i++) {
            const Agent *a = &t->evo.pop[i];
            if (a->alive && a != best) render_ghost(&a->car);    // seulement celles qui roulent encore
        }
        Car doree = best->car;                           // une copie de la meilleure, peinte en doré…
        doree.params.color[0] = 255;
        doree.params.color[1] = 200;
        doree.params.color[2] = 0;
        render_car(&doree);                              // … dessinée en dernier, par-dessus les autres
    render_end_world();
    render_training(&t->evo, &t->scores, NOMS_VITESSES[t->vitesse], t->sauve);
    if (t->courbe) render_curve(&t->scores);
}

// Rend la mémoire du sol, de la population et du circuit
void training_free(Training *t)
{
    render_terrain_free();
    history_free(&t->scores);    
    evo_free(&t->evo);
    world_free(&t->world);
}