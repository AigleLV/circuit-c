#ifndef RENDER_H
#define RENDER_H

#include "car.h"
#include "skid.h"
#include "track.h"
#include "terrain.h"
#include "race.h"

// ---- Menus et écrans ----
#define MENU_MAX 8

typedef struct {
    const char *titre;              // en gros au-dessus ("" = pas de titre)
    const char *choix[MENU_MAX];    // les lignes du menu
    bool        bientot[MENU_MAX];  // true : pas encore disponible (grisé)
    int         n;                  // nombre de choix
    int         sel;                // le choix sélectionné
} Menu;

void render_menu(const Menu *m, int y);                          // un menu centré, à partir de la hauteur y
void render_dim(void);                                           // assombrit tout l'écran (pause, résultats)
void render_results(const Race *r, const char *circuit, int n);  // les temps des n tours de la course
void render_record(float record, bool nouveau, int y);           // le record, centré à la hauteur y

void render_begin_world(const Car *suivie, float zoom);   // la caméra suit la voiture
void render_end_world(void);
void render_track(const Track *t);

void render_telemetry(const Car *c);
void render_skids(const Skids *s);

void render_car_preview(const Car *c, int x, int y, float zoom);   // la voiture au point (x, y) de l'écran

void render_hud(const Car *c, CarInput in);
void render_car(const Car *c);
void render_ghost(const Car *c);                                // la même voiture, transparente
void render_race_hud(const Race *r);                           // le panneau de course, en haut au milieu

void render_car_debug(const Car *c);
void render_track_debug(const Track *t);
void render_race_debug(const Track *t, const Race *r);       // les portes (la prochaine en jaune)

void render_terrain_init(const Terrain *t, const Track *tr);   // dessine le terrain UNE fois dans une texture
void render_terrain(void);                                      // affiche la texture (à chaque image)
void render_terrain_free(void);                                 // rend la mémoire de la carte graphique

#endif
