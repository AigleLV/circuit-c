#ifndef RENDER_H
#define RENDER_H

#include "car.h"
#include "skid.h"
#include "track.h"
#include "terrain.h"
#include "race.h"
#include "sensors.h"
#include "evo.h"
#include "history.h"

// Les fonctions sont dans le même ordre que dans render.c

// Un menu : ses lignes, et celle qui est sélectionnée
#define MENU_MAX 8                  // nombre max de lignes dans un menu

typedef struct {
    const char *titre;              // en gros au-dessus ("" = pas de titre)
    const char *choix[MENU_MAX];    // les lignes du menu
    bool        bientot[MENU_MAX];  // true : pas encore disponible (grisé)
    int         n;                  // nombre de choix
    int         sel;                // le choix sélectionné
} Menu;

// ---- Caméra ----
void render_begin_world(const Car *suivie, float zoom);         // ce qui suit bouge avec la voiture…
void render_end_world(void);                                    // … jusqu'ici
void render_begin_overview(const Terrain *t);                   // pareil, mais on voit tout le circuit

// ---- Sol ----
void render_track(const Track *t);                              // goudron, lignes blanches, ligne de départ
void render_terrain_init(const Terrain *t, const Track *tr);    // dessine le sol UNE fois dans une image (tr = NULL : parking)
void render_terrain(void);                                      // affiche cette image (à chaque image du jeu)
void render_terrain_free(void);                                 // rend la mémoire de la carte graphique
void render_skids(const Skids *s);                              // les traces de pneus

// ---- Voiture ----
void render_car(const Car *c);                                  // la voiture
void render_ghost(const Car *c);                                // la même voiture, transparente
void render_car_preview(const Car *c, int x, int y, float zoom);   // la voiture au point (x, y) de l'écran (menu)

// ---- Panneau de course ----
void render_race_hud(const Race *r);                            // chrono, tours et secteurs, en haut au milieu

// ---- Télémétrie (TAB) ----
void render_hud(const Car *c, CarInput in);                     // les chiffres, en haut à gauche
void render_telemetry(const Car *c);                            // les cercles d'adhérence, en haut à droite

// ---- Menus et écrans ----
void render_menu(const Menu *m, int y);                         // un menu centré, à partir de la hauteur y
void render_dim(void);                                          // assombrit tout l'écran (pause, résultats)
void render_results(const Race *r, const char *circuit, int n); // les temps des n tours de la course
void render_record(float record, bool nouveau, int y);          // le record, centré à la hauteur y

// ---- Debug (touche A) ----
void render_car_debug(const Car *c);                            // vitesse et accélération, en flèches
void render_track_debug(const Track *t);                        // les points de contrôle, avec leur numéro
void render_race_debug(const Track *t, const Race *r);          // les portes (la prochaine en jaune)

// ---- Rayon de l'IA ----
void render_rays(const Car *c, const float rays[SENSOR_RAYS]);  // ce que voit la voiture
void render_progress(const Track *t, const Car *c, const Progress *p);   // où est la voiture le long de la piste
void render_inputs(const float in[SENSOR_COUNT], const Progress *p, const Track *t);   // les chiffres de l'IA, en bas à gauche
void render_ai(int numero, float total, bool sauve);             // l'IA conduit : quel cerveau, et ses mètres parcourus
void render_training(const Evolution *e, const History *h, const char *vitesse, bool sauve);   // le panneau de l'entraînement
void render_curve(const History *h);                            // la courbe d'apprentissage, en bas à gauche

#endif
