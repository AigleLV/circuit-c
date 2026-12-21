#include "raylib.h"
#include "mode_play.h"
#include "render.h"

// Les écrans du jeu : on est toujours dans UN seul de ces états
typedef enum {
    ETAT_MENU,            // menu principal
    ETAT_CHOIX_CIRCUIT,   // liste des circuits
    ETAT_COURSE,          // on roule
    ETAT_PAUSE,           // course figée, menu par-dessus
    ETAT_RESULTATS,       // course finie : les temps
    ETAT_QUITTER          // la boucle s'arrête
} Etat;

#define FOND_MENU (Color){ 20, 24, 30, 255 }   // bleu nuit

static const char *CIRCUITS[3] = { "circuits/ovale.txt", "circuits/virages.txt", "circuits/chicanes.txt" };

static Menu menu_principal = {
    .titre   = "CIRCUIT",
    .choix   = { "Jouer", "Entraîner l'IA", "Regarder l'IA", "Quitter" },
    .bientot = { [1] = true, [2] = true },        // l'IA arrive aux étapes 9 à 11
    .n       = 4,
};
static Menu menu_circuits  = { .titre = "CHOIX DU CIRCUIT", .choix = { "Ovale", "Virages", "Chicanes", "Retour" }, .n = 4 };
static Menu menu_pause     = { .titre = "PAUSE", .choix = { "Reprendre", "Recommencer", "Menu principal" }, .n = 3 };
static Menu menu_resultats = { .titre = "", .choix = { "Recommencer", "Changer de circuit", "Menu principal" }, .n = 3 };

static Play play;   // static : une course est grosse (traces de pneus), on la garde hors de la pile

// Flèches haut/bas : bouger la sélection (en boucle). Renvoie le choix validé par Entrée, ou -1
static int menu_input(Menu *m)
{
    if (IsKeyPressed(KEY_DOWN)) m->sel = (m->sel + 1) % m->n;
    if (IsKeyPressed(KEY_UP))   m->sel = (m->sel - 1 + m->n) % m->n;
    if (IsKeyPressed(KEY_ENTER) && !m->bientot[m->sel]) return m->sel;
    return -1;
}

int main(int argc, char **argv)
{
    InitWindow(1280, 720, "CIRCUIT");
    SetTargetFPS(60);
    SetExitKey(KEY_NULL);                     // Échap ne ferme plus la fenêtre : c'est la touche pause

    Etat etat   = ETAT_MENU;
    bool charge = false;                 // un circuit est-il chargé dans play ?
    if (argc > 1) {                      // ./bin/circuit circuits/ovale.txt : directement en course
        charge = play_start(&play, argv[1]);
        if (charge) etat = ETAT_COURSE;
    }

    while (etat != ETAT_QUITTER && !WindowShouldClose()) {
        BeginDrawing();
        switch (etat) {
        case ETAT_MENU: {
            int c = menu_input(&menu_principal);
            ClearBackground(FOND_MENU);
            render_menu(&menu_principal, 150);
            if (c == 0) etat = ETAT_CHOIX_CIRCUIT;                                         // Jouer
            if (c == 3 || IsKeyPressed(KEY_ESCAPE)) etat = ETAT_QUITTER;             // Quitter
        } break;

        case ETAT_CHOIX_CIRCUIT: {
            int c = menu_input(&menu_circuits);
            ClearBackground(FOND_MENU);
            render_menu(&menu_circuits, 150);
            if (c >= 0 && c < 3) {                                          // un des 3 circuits
                charge = play_start(&play, CIRCUITS[c]);                                               // le charger
                if (charge) etat = ETAT_COURSE;
            }
            if (c == 3 || IsKeyPressed(KEY_ESCAPE)) etat = ETAT_MENU;       // Retour
        } break;

        case ETAT_COURSE:
            if (play_update(&play) == true) {                                                      // la course est finie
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
            render_results(&play.race, play.track.name, PLAY_LAPS);
            render_menu(&menu_resultats, 470);
            if (c == 0) { play_restart(&play); etat = ETAT_COURSE; }                             // Recommencer
            if (c == 1) { play_free(&play); charge = false; etat = ETAT_CHOIX_CIRCUIT; }         // Changer de circuit
            if (c == 2) { play_free(&play); charge = false; etat = ETAT_MENU; }                  // Menu principal
        } break;

        case ETAT_QUITTER:
            break;
        }
        EndDrawing();
    }

    if (charge) play_free(&play);        // fenêtre fermée en pleine course : on libère quand même
    CloseWindow();
    return 0;
}