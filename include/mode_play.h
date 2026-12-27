#ifndef MODE_PLAY_H
#define MODE_PLAY_H

#include <stdbool.h>
#include "car.h"
#include "skid.h"
#include "race.h"
#include "records.h"
#include "ghost.h"
#include "world.h"
#include "progress.h"
#include "nn.h"

#define PLAY_LAPS 3   // une course = 3 tours
#define PARKING_W 300.0f   // taille du parking, m
#define PARKING_H 200.0f

// Tout ce qu'il faut pour une course : avant, c'étaient les variables locales de mode_play_run
typedef struct {
    World    world;         // le circuit et son terrain
    Car      car;
    Race     race;
    Progress progress;      // où en est la voiture sur le circuit
    Skids    skids;
    Ghost    trace;         // le tour en cours, en train de s'enregistrer
    Ghost    ghost;         // le meilleur tour : c'est lui qu'on rejoue    
    CarInput input;         // les commandes de la dernière image (pour le HUD)
    const char *voiture;    // le fichier de la voiture choisie    
    float    zoom;
    float    accumulator;
    bool     show_hud;
    bool     debug;
    bool     new_record;    // un record a été battu pendant cette course
    bool     libre;         // true : le parking, sans circuit ni chrono    
    bool      ia;           // true : c'est le cerveau qui conduit
    int       numero;       // le numéro du cerveau : c'est aussi sa graine
    NeuralNet cerveau;
    bool      sauve;        // true : ce cerveau est dans le fichier    
} Play;

bool play_watch(Play *p);                         // donne le volant au champion de ce circuit et de cette voiture
bool play_start(Play *p, const char *circuit, const char *voiture);   // charge le circuit et la voiture ; false si erreur
void play_restart(Play *p);                       // voiture sur la grille, chrono et traces à zéro
bool play_update(Play *p, Records *rs);           // une image de jeu ; true quand la course est finie
void play_draw(const Play *p);                    // la piste, la voiture, les panneaux
void play_free(Play *p);                          // rend la mémoire du circuit

#endif