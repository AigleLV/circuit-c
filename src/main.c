#include <stdio.h>     // snprintf
#include <string.h>
#include "headless.h"

#include "records.h"
#include <stddef.h>    // NULL
#include "raylib.h"
#include "mode_train.h"
#include "mode_play.h"
#include "render.h"
#include "train.h"
#include "ai.h"
#include "eval.h"

// ============================================================
//  RÉGLAGES ET DONNÉES
// ============================================================

// Les écrans du jeu : on est toujours dans UN seul de ces états
typedef enum {
    ETAT_MENU,            // menu principal
    ETAT_CHOIX_CIRCUIT,   // liste des circuits
    ETAT_CHOIX_VOITURE,   // choix de la voiture
    ETAT_COURSE,          // on roule
    ETAT_PAUSE,           // course figée, menu par-dessus
    ETAT_RESULTATS,       // course finie : les temps
    ETAT_CHOIX_ENTRAINEMENT,   // sur quel circuit entraîner l'IA
    ETAT_ENTRAINEMENT,    // l'IA apprend
    ETAT_QUITTER          // la boucle s'arrête
} Etat;

// Ce qu'on fait avec la voiture et le circuit choisis. Même ordre que les lignes du menu principal
typedef enum { MODE_JOUER, MODE_ENTRAINER, MODE_REGARDER } Mode;

#define FOND_MENU (Color){ 20, 24, 30, 255 }   // bleu nuit

// Les fichiers des circuits et des voitures, dans l'ordre des menus
static const char *CIRCUITS[] = { 
    "circuits/ovale.txt", 
    "circuits/virages.txt", 
    "circuits/chicanes.txt",
    "circuits/grand.txt",
    "circuits/dragon.txt"
};

static const char *VOITURES[] = { 
    "voitures/gt.txt", 
    "voitures/drift.txt", 
    "voitures/rallye.txt", 
    "voitures/f1.txt" 
};

#define NB_CIRCUITS ((int)(sizeof CIRCUITS / sizeof CIRCUITS[0]))
#define NB_VOITURES ((int)(sizeof VOITURES / sizeof VOITURES[0]))

// Refuse de compiler si le menu déborde (+2 : Parking et Retour, +1 : Retour)
_Static_assert(NB_CIRCUITS + 2 <= MENU_MAX, "trop de circuits : augmenter MENU_MAX");
_Static_assert(NB_VOITURES + 1 <= MENU_MAX, "trop de voitures : augmenter MENU_MAX");

// Les menus du jeu
static Menu menu_principal = {
    .titre   = "CIRCUIT",
    .choix   = { "Jouer", "Entraîner l'IA", "Regarder l'IA", "Quitter" },
    .n       = 4,
};
static Menu menu_voitures  = { .titre = "CHOIX DE LA VOITURE" };   // rempli par load_vitrine
static Menu menu_circuits  = { .titre = "CHOIX DU CIRCUIT" };      // rempli par update_circuit_menu
static Menu menu_entrainement = { .titre = "" };                   // rempli par load_noms et update_ia_menu
static Menu menu_pause     = { .titre = "PAUSE", .choix = { "Reprendre", "Recommencer", "Menu principal" }, .n = 3 };
static Menu menu_resultats = { .titre = "", .choix = { "Recommencer", "Changer de circuit", "Menu principal" }, .n = 3 };

static Play play;   // static : une course est grosse (traces de pneus), on la garde hors de la pile
static Training training;   // l'entraînement de l'IA (200 voitures)

static char    noms[NB_CIRCUITS][64];    // les noms des circuits, lus dans les fichiers (name)
static Car     vitrine[NB_VOITURES];     // les voitures montrées dans le menu
static Records records;                  // les meilleurs temps, lus au démarrage

// ============================================================
//  PRÉPARER LES MENUS
// ============================================================

// Lit le nom de chaque circuit dans son fichier
static void load_noms(void)
{
    for (int i = 0; i < NB_CIRCUITS; i++) {
        Track t;
        bool ok = track_load(&t, CIRCUITS[i]);
        snprintf(noms[i], sizeof noms[i], "%s", ok ? t.name : "(erreur)");
        if (ok) track_free(&t);
        menu_entrainement.choix[i] = noms[i];
    }
    menu_entrainement.choix[NB_CIRCUITS] = "Retour";
    menu_entrainement.n = NB_CIRCUITS + 1;
}

// Lit les voitures et met leurs noms dans le menu
static void load_vitrine(void)
{
    for (int i = 0; i < NB_VOITURES; i++) {
        car_init(&vitrine[i], (Vec2){ 0.0f, 0.0f }, 0.0f);
        car_params_load(&vitrine[i].params, VOITURES[i]);   // les réglages de la voiture i
        menu_voitures.choix[i] = vitrine[i].params.name;    // son nom
    }
    menu_voitures.choix[NB_VOITURES] = "Retour";            // après la boucle
    menu_voitures.n = NB_VOITURES + 1;
}

// Réécrit les lignes du menu des circuits : le nom, et le record de la voiture v s'il y en a un
static void update_circuit_menu(int v)
{
    static char lignes[NB_CIRCUITS][96];     // static : le menu garde l'adresse de ces textes
    for (int i = 0; i < NB_CIRCUITS; i++) {
        float record = records_get(&records, noms[i], vitrine[v].params.name);
        char  temps[16];
        format_time(record, temps, sizeof temps);
        if (record > 0.0f) snprintf(lignes[i], sizeof lignes[i], "%s   %s", noms[i], temps);
        else               snprintf(lignes[i], sizeof lignes[i], "%s", noms[i]);
        menu_circuits.choix[i] = lignes[i];
    }
    menu_circuits.choix[NB_CIRCUITS]     = "Parking (entraînement)";
    menu_circuits.choix[NB_CIRCUITS + 1] = "Retour";
    menu_circuits.n = NB_CIRCUITS + 2;
}

// Prépare le menu des circuits pour l'IA. Pour la regarder, il faut un champion entraîné avec la voiture v
static void update_ia_menu(int v, Mode mode)
{
    menu_entrainement.titre = (mode == MODE_REGARDER) ? "REGARDER L'IA" : "ENTRAÎNER L'IA";
    for (int i = 0; i < NB_CIRCUITS; i++) {
        char path[128];
        ai_path(path, sizeof path, noms[i], vitrine[v].params.name);
        menu_entrainement.bientot[i] = (mode == MODE_REGARDER && !FileExists(path));   // pas de champion : grisé
    }
}


// Flèches haut/bas : bouger la sélection (en boucle). Renvoie le choix validé par Entrée, ou -1
static int menu_input(Menu *m)
{
    if (IsKeyPressed(KEY_DOWN)) m->sel = (m->sel + 1) % m->n;
    if (IsKeyPressed(KEY_UP))   m->sel = (m->sel - 1 + m->n) % m->n;
    if (IsKeyPressed(KEY_ENTER) && !m->bientot[m->sel]) return m->sel;
    return -1;
}

// ============================================================
//  LE JEU
// ============================================================

// Ouvre la fenêtre, puis à chaque image : lire les touches et dessiner l'écran en cours
int main(int argc, char **argv)
{
    if (argc > 1 && strcmp(argv[1], "--headless") == 0) {        // ./bin/circuit --headless [circuit] : sans fenêtre
        return headless_run(argc > 2 ? argv[2] : CIRCUITS[0], VOITURES[0]);
    }
    
    if (argc > 1 && strcmp(argv[1], "--train") == 0) {           // ./bin/circuit --train [circuit] : entraîner l'IA
        return train_run(argc > 2 ? argv[2] : CIRCUITS[0], argc > 3 ? argv[3] : VOITURES[0]);
    }
    if (argc > 2 && strcmp(argv[1], "--eval") == 0) {            // ./bin/circuit --eval cerveau [voiture] : l'examen sur tous les circuits
        return eval_run(argv[2], argc > 3 ? argv[3] : VOITURES[0], CIRCUITS, NB_CIRCUITS);
    }

    InitWindow(1280, 720, "CIRCUIT");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);                     // Échap ne ferme plus la fenêtre : c'est la touche pause

    records_load(&records, RECORDS_FILE);
    load_noms();       // les noms des circuits
    load_vitrine();

    Etat etat   = ETAT_MENU;
    Mode mode   = MODE_JOUER;            // jouer, entraîner l'IA ou la regarder
    bool charge = false;                 // un circuit est-il chargé dans play ?
    int  voiture = 0;                    // la voiture choisie    
    if (argc > 1) {                      // ./bin/circuit circuits/ovale.txt : directement en course
        charge = play_start(&play, argv[1], VOITURES[voiture]);
        if (charge) etat = ETAT_COURSE;
    }

    while (etat != ETAT_QUITTER && !WindowShouldClose()) {
        BeginDrawing();
        switch (etat) {
        case ETAT_MENU: {
            int c = menu_input(&menu_principal);
            ClearBackground(FOND_MENU);
            render_menu(&menu_principal, 150);
            if (c >= 0 && c <= 2) {                      // Jouer, Entraîner l'IA, Regarder l'IA : on choisit d'abord la voiture
                mode = (Mode)c;
                load_vitrine();
                etat = ETAT_CHOIX_VOITURE;
            }
            if (c == 3 || IsKeyPressed(KEY_ESCAPE)) etat = ETAT_QUITTER;             // Quitter
        } break;

        case ETAT_CHOIX_CIRCUIT: {
            int c = menu_input(&menu_circuits);
            ClearBackground(FOND_MENU);
            render_menu(&menu_circuits, 150);
            if (c >= 0 && c <= NB_CIRCUITS) {                    // un circuit, ou le parking
                const char *chemin = (c < NB_CIRCUITS) ? CIRCUITS[c] : NULL;   // NULL = parking
                charge = play_start(&play, chemin, VOITURES[voiture]);
                if (charge) etat = ETAT_COURSE;
            }
            if (c == NB_CIRCUITS + 1 || IsKeyPressed(KEY_ESCAPE)) etat = ETAT_CHOIX_VOITURE;   // Retour
        } break;

        case ETAT_COURSE:
            if (play_update(&play, &records) == true) {                     // la course est finie
                menu_resultats.sel = 0;
                etat = ETAT_RESULTATS;
            }
            play_draw(&play);
            if (IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) {
                menu_pause.sel = 0;                                         // le curseur sur « Reprendre »
                etat = ETAT_PAUSE;
            }
            break;

        case ETAT_PAUSE: {
            int c = menu_input(&menu_pause);
            play_draw(&play);            // la course, figée
            render_dim();
            render_menu(&menu_pause, 200);
            if (c == 0 || IsKeyPressed(KEY_ESCAPE) || IsKeyPressed(KEY_P)) etat = ETAT_COURSE;   // Reprendre
            if (c == 1) { play_restart(&play); etat = ETAT_COURSE; }                             // Recommencer
            if (c == 2) { play_free(&play); charge = false; etat = ETAT_MENU; }                  // Menu principal
        } break;

        case ETAT_RESULTATS: {
            int c = menu_input(&menu_resultats);
            play_draw(&play);
            render_dim();
            render_results(&play.race, play.world.track.name, PLAY_LAPS);
            render_record(records_get(&records, play.world.track.name, play.car.params.name), play.new_record, 435);
            render_menu(&menu_resultats, 470);
            if (c == 0) { play_restart(&play); etat = ETAT_COURSE; }                             // Recommencer
            if (c == 1) {                                                                        // Changer de circuit
                play_free(&play);
                charge = false;
                update_circuit_menu(voiture);
                etat = (mode == MODE_JOUER) ? ETAT_CHOIX_CIRCUIT : ETAT_CHOIX_ENTRAINEMENT;
            }
            if (c == 2) { play_free(&play); charge = false; etat = ETAT_MENU; }                  // Menu principal
        } break;

        case ETAT_CHOIX_VOITURE: {
            int c = menu_input(&menu_voitures);
            ClearBackground(FOND_MENU);
            render_menu(&menu_voitures, 100);
            if (menu_voitures.sel < NB_VOITURES) {                                  // pas sur « Retour » : on montre la voiture
                Car *v = &vitrine[menu_voitures.sel];
                v->heading += 0.8f * GetFrameTime();         // elle tourne doucement
                render_car_preview(v, GetScreenWidth() / 2, 530, 5.0f);
            }
            if (c >= 0 && c < NB_VOITURES) {             // retenir le choix, passer aux circuits
                voiture = c;
                update_circuit_menu(c);
                update_ia_menu(c, mode);
                etat = (mode == MODE_JOUER) ? ETAT_CHOIX_CIRCUIT : ETAT_CHOIX_ENTRAINEMENT;
            }
            if (c == NB_VOITURES|| IsKeyPressed(KEY_ESCAPE)) etat = ETAT_MENU;
        } break;        

        case ETAT_CHOIX_ENTRAINEMENT: {
            int c = menu_input(&menu_entrainement);
            ClearBackground(FOND_MENU);
            render_menu(&menu_entrainement, 150);
            if (c >= 0 && c < NB_CIRCUITS && mode == MODE_ENTRAINER) {
                if (training_start(&training, CIRCUITS[c], VOITURES[voiture])) etat = ETAT_ENTRAINEMENT;
            }
            if (c >= 0 && c < NB_CIRCUITS && mode == MODE_REGARDER) {
                charge = play_start(&play, CIRCUITS[c], VOITURES[voiture]);
                if (charge) { play_watch(&play); etat = ETAT_COURSE; }       // une course, mais c'est l'IA qui conduit
            }
            if (c == NB_CIRCUITS || IsKeyPressed(KEY_ESCAPE)) etat = ETAT_CHOIX_VOITURE;         // Retour
        } break;

        case ETAT_ENTRAINEMENT:
            training_update(&training);                  // calculer
            training_draw(&training);                    // dessiner
            if (IsKeyPressed(KEY_ESCAPE)) { training_free(&training); etat = ETAT_MENU; }
            break;


        case ETAT_QUITTER:
            break;
        }
        EndDrawing();
    }

    if (etat == ETAT_ENTRAINEMENT) training_free(&training);
    if (charge) play_free(&play);        // fenêtre fermée en pleine course : on libère quand même
    CloseWindow();
    return 0;
}
