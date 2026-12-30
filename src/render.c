// Tout ce qui est dessiné à l'écran. C'est le seul fichier qui convertit les mètres en pixels.
//
// Sommaire :
//   1. Outils             mètres -> pixels
//   2. Caméra             la vue qui suit la voiture
//   3. Sol                piste, vibreurs, parking, terrain, traces de pneus
//   4. Voiture            la voiture, le fantôme, l'aperçu du menu
//   5. Panneau de course  chrono, tours, secteurs
//   6. Télémétrie         vitesse, forces, adhérence (TAB)
//   7. Menus et écrans    menus, pause, résultats, record
//   8. Debug              vecteurs, points de contrôle, portes (A)

#include <math.h>
#include <stdio.h>
#include "raylib.h"

#include "render.h"
#include "skid.h"

// ============================================================
//  1. OUTILS
// ============================================================

#define PIXELS_PER_METER 10.0f

// Convertit une position du monde (mètres) en position de dessin (pixels)
static Vector2 to_screen(Vec2 p)
{
    return (Vector2){ p.x * PIXELS_PER_METER, p.y * PIXELS_PER_METER };
}

// ============================================================
//  2. CAMÉRA
// ============================================================

// Commence le dessin du monde : tout ce qui suit bouge avec la voiture, jusqu'à render_end_world
void render_begin_world(const Car *suivie, float zoom)
{
    Camera2D cam = { 0 };
    cam.offset = (Vector2){ GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f };                 // le centre de l'écran, en pixels
    cam.target = to_screen(suivie->pos);                 // la voiture, convertie en pixels
    cam.zoom   = zoom;
    BeginMode2D(cam);
}

// La même chose, mais la caméra recule assez pour voir tout le terrain
void render_begin_overview(const Terrain *t)
{
    float largeur = t->w * TERRAIN_CELL * PIXELS_PER_METER;       // la taille du terrain, en pixels, sans zoom
    float hauteur = t->h * TERRAIN_CELL * PIXELS_PER_METER;
    Vector2 coin  = to_screen(t->origin);
    Camera2D cam = { 0 };
    cam.offset = (Vector2){ GetScreenWidth() / 2.0f, GetScreenHeight() / 2.0f };
    cam.target = (Vector2){ coin.x + largeur / 2.0f, coin.y + hauteur / 2.0f };      // le milieu du terrain
    cam.zoom   = fminf(GetScreenWidth() / largeur, GetScreenHeight() / hauteur);     // le plus petit des deux : rien ne dépasse
    BeginMode2D(cam);
}


// Finit le dessin du monde : ce qui suit reste fixe à l'écran
void render_end_world(void)
{
    EndMode2D();
}

// ============================================================
//  3. SOL
// ============================================================

#define CURB_STRIPE 2.0f   // longueur d'une rayure de vibreur, m

static RenderTexture2D sol;        // l'image du terrain, dans la mémoire de la carte graphique
static Vector2         sol_coin;   // où la poser dans le monde : son coin haut-gauche, en pixels

// Un point du bord : à gauche (cote = -1) ou à droite (cote = +1) de la ligne centrale
static Vector2 bord(const TrackPoint *p, float demi, float cote)
{
    return to_screen(vec2_add(p->pos, vec2_scale(p->normal, cote * demi)));
}

// La piste : le goudron, les lignes blanches des bords et la ligne de départ
void render_track(const Track *t)
{
    float demi = t->width / 2.0f;

    // 1. Le goudron : un quadrilatère entre chaque point et le suivant
    for (int i = 0; i < t->count; i++) {
        const TrackPoint *a = &t->pts[i];
        const TrackPoint *b = &t->pts[(i + 1) % t->count];     // le suivant (le dernier rejoint le premier)
        Vector2 ag = bord(a, demi, -1.0f);
        Vector2 ad = bord(a, demi, +1.0f);
        Vector2 bg = bord(b, demi, -1.0f);
        Vector2 bd = bord(b, demi, +1.0f);
        DrawTriangle(ag, ad, bd, DARKGRAY);       // ⚠️ l'ordre des sommets compte
        DrawTriangle(ag, bd, bg, DARKGRAY);
    }

    // 2. Les lignes blanches des bords, par-dessus le goudron
    for (int i = 0; i < t->count; i++) {
        const TrackPoint *a = &t->pts[i];
        const TrackPoint *b = &t->pts[(i + 1) % t->count];
        DrawLineEx(bord(a, demi, -1.0f), bord(b, demi, -1.0f), 3.0f, RAYWHITE);   // bord gauche
        DrawLineEx(bord(a, demi, +1.0f), bord(b, demi, +1.0f), 3.0f, RAYWHITE);   // bord droit
    }

    // 3. La ligne de départ, en travers de la piste au point 0
    const TrackPoint *d = &t->pts[0];
    DrawLineEx(bord(d, demi, -1.0f), bord(d, demi, +1.0f), 8.0f, RAYWHITE);
}

// Un vibreur : une bande entre les distances d0 et d1 de la ligne centrale (négatif = à gauche),
// rouge et blanc en alternance tous les CURB_STRIPE mètres
static void draw_curb(const Track *t, float d0, float d1)
{
    for (int i = 0; i < t->count; i++) {
        const TrackPoint *a = &t->pts[i];
        const TrackPoint *b = &t->pts[(i + 1) % t->count];
        Vector2 ag = bord(a, d0, 1.0f), ad = bord(a, d1, 1.0f);
        Vector2 bg = bord(b, d0, 1.0f), bd = bord(b, d1, 1.0f);
        Color c = (int)(a->s / CURB_STRIPE) % 2 == 0 ? RED : RAYWHITE;
        DrawTriangle(ag, ad, bd, c);
        DrawTriangle(ag, bd, bg, c);
    }
}

// Le parking. largeur et hauteur sont en pixels ; le point (0, 0) est au milieu
static void draw_parking(float largeur, float hauteur)
{
    const float m = PIXELS_PER_METER;            // 1 mètre, en pixels
    DrawRectangleV((Vector2){ -largeur / 2.0f, -hauteur / 2.0f }, (Vector2){ largeur, hauteur }, DARKGRAY);

    // 1. Les places de parking, contre les murs du haut et du bas : une ligne tous les 3 m
    for (float x = -largeur / 2.0f + 6.0f * m; x <= largeur / 2.0f - 6.0f * m; x += 3.0f * m) {
        DrawLineEx((Vector2){ x, -hauteur / 2.0f }, (Vector2){ x, -hauteur / 2.0f + 7.0f * m }, 3.0f, RAYWHITE);
        DrawLineEx((Vector2){ x,  hauteur / 2.0f }, (Vector2){ x,  hauteur / 2.0f - 7.0f * m }, 3.0f, RAYWHITE);
    }

    // 2. Trois ronds, pour tourner autour en glisse
    for (int k = -1; k <= 1; k++) {
        Vector2 c = { k * 60.0f * m, -30.0f * m };
        DrawRing(c, 15.0f * m, 15.4f * m, 0.0f, 360.0f, 72, YELLOW);
        DrawCircleV(c, 0.6f * m, ORANGE);
    }

    // 3. La ligne d'accélération et de freinage : une marque tous les 25 m
    float y = 50.0f * m;
    for (int d = 0; d <= 250; d += 25) {
        float x = -125.0f * m + d * m;
        DrawLineEx((Vector2){ x, y - 6.0f * m }, (Vector2){ x, y + 6.0f * m }, 4.0f, d % 100 == 0 ? YELLOW : RAYWHITE);
        DrawText(TextFormat("%d m", d), (int)x + 8, (int)(y + 6.5f * m), 20, RAYWHITE);
    }
}

// Dessine tout le sol UNE seule fois dans une image : herbe, sable, vibreurs, piste, murs.
// tr = NULL : le parking
void render_terrain_init(const Terrain *t, const Track *tr)
{
    float largeur = t->w * TERRAIN_CELL * PIXELS_PER_METER;   // taille de l'image, en pixels
    float hauteur = t->h * TERRAIN_CELL * PIXELS_PER_METER;
    sol      = LoadRenderTexture((int)largeur, (int)hauteur);   // ⚠️ elle veut des int
    sol_coin = to_screen(t->origin);

    Camera2D cam = { 0 };
    cam.target = sol_coin;                       // le coin du terrain (dans le monde)…
    cam.offset = (Vector2){ 0.0f, 0.0f };   // … va dans le coin de l'image
    cam.zoom   = 1.0f;

    BeginTextureMode(sol);                  // à partir d'ici, on dessine DANS l'image
        ClearBackground(DARKGREEN);         // 1. l'herbe partout
        BeginMode2D(cam);
            if (tr == NULL) {
                draw_parking(largeur, hauteur);
            } else {
                for (int k = 0; k < tr->sand_count; k++) {                              // 2. le sable
                    DrawCircleV(to_screen(tr->sand[k].center), tr->sand[k].radius * PIXELS_PER_METER, BEIGE);      // rayon en PIXELS
                }
                float demi = tr->width / 2.0f;
                draw_curb(tr, -demi - CURB_WIDTH, -demi);                               // 3. vibreur gauche
                draw_curb(tr, demi, demi + CURB_WIDTH);                                 //    vibreur droit
                render_track(tr);                                                       // 4. la piste
            }

            float mur = ceilf(WALL_WIDTH / TERRAIN_CELL) * TERRAIN_CELL * PIXELS_PER_METER;   // 5. les murs
            DrawRectangleV(sol_coin, (Vector2){ largeur, mur }, GRAY);                         // haut
            DrawRectangleV((Vector2){ sol_coin.x, sol_coin.y + hauteur - mur }, (Vector2){ largeur, mur }, GRAY);   // bas
            DrawRectangleV(sol_coin, (Vector2){ mur, hauteur }, GRAY);                         // gauche
            DrawRectangleV((Vector2){ sol_coin.x + largeur - mur, sol_coin.y }, (Vector2){ mur, hauteur }, GRAY);   // droite
        EndMode2D();
    EndTextureMode();                       // fin : on dessine de nouveau à l'écran
}

// Affiche l'image du sol (à chaque image du jeu)
void render_terrain(void)
{
    // Piège : OpenGL range les images de rendu la tête en bas.
    // Une hauteur NÉGATIVE dans le rectangle source la remet à l'endroit.
    Rectangle source = { 0.0f, 0.0f, (float)sol.texture.width, -(float)sol.texture.height };
    DrawTextureRec(sol.texture, source, sol_coin, WHITE);
}

// Rend la mémoire de l'image du sol à la carte graphique
void render_terrain_free(void)
{
    UnloadRenderTexture(sol);
}

// Les traces de pneus laissées par les glissades
void render_skids(const Skids *s)
{
    for (int i = 0; i < s->count; i++) {
        DrawLineEx(to_screen(s->seg[i].a), to_screen(s->seg[i].b), 3.0f, Fade(BLACK, 0.35f));
    }
}

// ============================================================
//  4. VOITURE
// ============================================================

// Un rectangle posé sur la voiture. (x, y) = son centre, en mètres depuis le centre de la voiture :
// x vers l'avant, y vers la droite. angle = rotation en plus de celle de la voiture (roues avant)
static void draw_part(const Car *c, float x, float y, float longueur, float largeur, float angle, Color couleur)
{
    Vec2 avant  = vec2_from_angle(c->heading);
    Vec2 droite = { -avant.y, avant.x };
    Vec2 centre = vec2_add(c->pos, vec2_add(vec2_scale(avant, x), vec2_scale(droite, y)));     // x mètres vers l'avant, y vers la droite
    Vector2   p = to_screen(centre);
    Rectangle r = { p.x, p.y, longueur * PIXELS_PER_METER, largeur * PIXELS_PER_METER };
    Vector2   pivot = { r.width / 2.0f, r.height / 2.0f };   // on tourne autour du centre du rectangle
    DrawRectanglePro(r, pivot, (c->heading + angle) * RAD2DEG, couleur);
}

// La voiture : roues, carrosserie, bande, vitres et phares
void render_car(const Car *c)
{
    const CarParams *p = &c->params;
    Color caisse = { p->color[0], p->color[1], p->color[2], 255 };
    Color bande  = { p->stripe[0], p->stripe[1], p->stripe[2], 255 };
    Color vitre  = { 25, 35, 50, 255 };
    float voie   = CAR_TRACK / 2.0f;

    // 1. Les roues, dessous : elles dépassent un peu. Celles de devant tournent avec le volant
    draw_part(c,  p->cg_to_front, -voie, 0.8f, 0.3f, c->steer, BLACK);
    draw_part(c,  p->cg_to_front,  voie, 0.8f, 0.3f, c->steer, BLACK);
    draw_part(c, -p->cg_to_rear,  -voie, 0.8f, 0.3f, 0.0f, BLACK);
    draw_part(c, -p->cg_to_rear,   voie, 0.8f, 0.3f, 0.0f, BLACK);

    // 2. La carrosserie, puis la bande sur toute la longueur
    draw_part(c, 0.0f, 0.0f, CAR_LENGTH, CAR_WIDTH - 0.3f, 0.0f, caisse);
    draw_part(c, 0.0f, 0.0f, CAR_LENGTH, 0.4f, 0.0f, bande);

    // 3. Pare-brise, lunette arrière, phares
    draw_part(c,  0.5f, 0.0f, 0.7f, 1.3f, 0.0f, vitre);
    draw_part(c, -1.4f, 0.0f, 0.4f, 1.2f, 0.0f, vitre);
    draw_part(c,  2.1f, -0.55f, 0.25f, 0.35f, 0.0f, YELLOW);
    draw_part(c,  2.1f,  0.55f, 0.25f, 0.35f, 0.0f, YELLOW);
}

// Le fantôme : la même voiture, transparente et sans les détails
void render_ghost(const Car *c)
{
    const CarParams *p = &c->params;
    Color caisse = { p->color[0], p->color[1], p->color[2], 90 };    // 4e valeur : 0 = invisible, 255 = opaque
    Color bande  = { p->stripe[0], p->stripe[1], p->stripe[2], 90 };
    draw_part(c, 0.0f, 0.0f, CAR_LENGTH, CAR_WIDTH - 0.3f, 0.0f, caisse);
    draw_part(c, 0.0f, 0.0f, CAR_LENGTH, 0.4f, 0.0f, bande);
}

// La voiture en grand au point (x, y) de l'écran, pour le menu
void render_car_preview(const Car *c, int x, int y, float zoom)
{
    Camera2D cam = { 0 };
    cam.offset = (Vector2){ (float)x, (float)y };
    cam.target = to_screen(c->pos);
    cam.zoom   = zoom;
    BeginMode2D(cam);
        render_car(c);
    EndMode2D();
}

// ============================================================
//  5. PANNEAU DE COURSE
// ============================================================

#define PANEL_W 420   // largeur du panneau, pixels
#define PANEL_H 140   // hauteur

// Un temps "1:05.432", ou des tirets s'il n'y en a pas encore (t = 0)
static void time_text(float t, char *buf, int size)
{
    if (t > 0.0f) format_time(t, buf, size);
    else          snprintf(buf, size, "-:--.---");
}

// Le panneau en haut au milieu : tour, chrono, dernier et meilleur tour, secteurs
void render_race_hud(const Race *r)
{
    const int x = (GetScreenWidth() - PANEL_W) / 2;   // centré horizontalement
    int y = 5;
    char buf[16];

    DrawRectangle(x, y, PANEL_W, PANEL_H, Fade(BLACK, 0.5f));

    // 1. Numéro du tour à gauche, chrono en gros à droite
    DrawText(TextFormat("TOUR %d", r->laps + 1), x + 10, y + 10, 20, LIGHTGRAY);
    if (r->started && !r->valid) DrawText("INVALIDE", x + 10, y + 32, 20, RED);
    format_time(r->lap_time, buf, sizeof buf);
    int w = MeasureText(buf, 40);                     // largeur du texte en pixels
    DrawText(buf, x + PANEL_W - 10 - w, y + 8, 40, r->valid ? RAYWHITE : RED);   // aligné à droite
    y += 58;

    // 2. Dernier tour (rouge s'il était invalide, violet si c'est le record) et meilleur tour
    time_text(r->last_lap, buf, sizeof buf);
    Color c = LIGHTGRAY;
    if (r->last_lap > 0.0f && !r->last_valid) c = RED;
    if (r->last_lap > 0.0f && r->last_lap == r->best_lap) c = PURPLE;
    DrawText(TextFormat("Dernier  %s", buf), x + 10, y, 20, c);
    time_text(r->best_lap, buf, sizeof buf);
    const char *meilleur = TextFormat("Meilleur  %s", buf);
    DrawText(meilleur, x + PANEL_W - 10 - MeasureText(meilleur, 20), y, 20, RAYWHITE);
    y += 28;

    // 3. Les 3 secteurs : violet = record, orange = plus lent, gris = en cours ou pas de temps
    const int gap = 6;                                                          // espace entre 2 cases
    const int bw  = (PANEL_W - 20 - (RACE_SECTORS - 1) * gap) / RACE_SECTORS;   // largeur d'une case
    for (int k = 0; k < RACE_SECTORS; k++) {
        int  bx       = x + 10 + k * (bw + gap);
        bool en_cours = r->started && k == r->sector;
        bool ancien   = r->started && k > r->sector;      // ce temps date du tour précédent
        float t;
        Color fond;
        if (en_cours) {
            t    = r->lap_time - r->sector_start;          // le chrono du secteur, en direct
            fond = DARKGRAY;
        } else {
            t    = r->sector_time[k];
            fond = (t == 0.0f) ? DARKGRAY : (r->sector_best[k] ? VIOLET : ORANGE);
        }
        Color texte = RAYWHITE;
        if (ancien) {                                 // tour précédent : en plus sombre
            fond  = ColorBrightness(fond, -0.6f);
            texte = LIGHTGRAY;
        }
        DrawRectangle(bx, y, bw, 40, fond);
        if (en_cours) DrawRectangleLines(bx, y, bw, 40, RAYWHITE);
        DrawText(TextFormat("S%d", k + 1), bx + 6, y + 4, 10, texte);
        const char *txt = (t > 0.0f) ? TextFormat("%.3f", t) : "-.---";
        DrawText(txt, bx + (bw - MeasureText(txt, 20)) / 2, y + 12, 20, texte);
    }
}

// ============================================================
//  6. TÉLÉMÉTRIE
// ============================================================

// Les chiffres de la voiture en haut à gauche : vitesse, roues, forces, dérive, poids, sol
void render_hud(const Car *c, CarInput in)
{
    const int x = 15;      // marge à gauche
    const int h = 22;      // hauteur d'une ligne
    int y = 15;            // position de la ligne en cours

    DrawRectangle(5, 5, 330, 9 * h + 10, Fade(BLACK, 0.5f));   // fond semi-transparent

    DrawText(TextFormat("Vitesse  : %.0f km/h", vec2_len(c->vel) * 3.6f), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Roues    : %+.1f deg", c->steer * RAD2DEG), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Rotation : %+.1f deg/s", c->yaw_rate * RAD2DEG), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Force    : %+.0f N", c->force), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Gaz %.0f  Frein %.0f  Volant %+.0f", in.throttle, in.brake, in.steer), x, y, 20, LIGHTGRAY);
    y += h;
    DrawText(TextFormat("Derive AV %+.1f  AR %+.1f deg", c->slip_front * RAD2DEG, c->slip_rear * RAD2DEG), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Poids AV %.0f  AR %.0f N", c->load_front, c->load_rear), x, y, 20, RAYWHITE);
    y += h;
    DrawText(TextFormat("Sol AV %.2f  AR %.2f", c->ground_grip_front, c->ground_grip_rear), x, y, 20, RAYWHITE);
    y += h;
    DrawFPS(x, y);
}

// Un cercle d'adhérence : le point montre la force du pneu, le bord du cercle est sa limite.
// Point rouge : le pneu glisse
static void draw_friction_circle(int cx, int cy, int r, float fx, float fy,
                                 float poids, float grip, bool glisse, const char *nom)
{
    DrawCircleLines(cx, cy, (float)r, RAYWHITE);
    DrawLine(cx - r, cy, cx + r, cy, Fade(RAYWHITE, 0.3f));
    DrawLine(cx, cy - r, cx, cy + r, Fade(RAYWHITE, 0.3f));

    float max = grip * poids;
    if (max > 1.0f) {
        int px = cx + (int)(fy / max * r);     // à droite : le pneu pousse vers la droite
        int py = cy - (int)(fx / max * r);     // en haut  : le pneu pousse vers l'avant
        DrawCircle(px, py, 6.0f, glisse ? RED : LIME);
    }

    float mu = (poids > 1.0f) ? sqrtf(fx * fx + fy * fy) / poids : 0.0f;
    DrawText(TextFormat("%s mu %.2f", nom, mu), cx - r, cy + r + 8, 20, RAYWHITE);
}

// Les deux cercles d'adhérence en haut à droite : pneus avant et arrière
void render_telemetry(const Car *c)
{
    const int r  = 50;
    const int x0 = GetScreenWidth() - 260;

    DrawRectangle(x0 - 10, 5, 255, 2 * r + 50, Fade(BLACK, 0.5f));
    draw_friction_circle(x0 + r + 5,      15 + r, r, c->fx_front, c->fy_front,
                         c->load_front, c->params.grip_front, c->sliding_front, "AV");
    draw_friction_circle(x0 + 3 * r + 30, 15 + r, r, c->fx_rear, c->fy_rear,
                         c->load_rear, c->params.grip_rear, c->sliding_rear, "AR");
}

// ============================================================
//  7. MENUS ET ÉCRANS
// ============================================================

// Un menu centré, à partir de la hauteur y : titre, choix, et l'aide en bas de l'écran
void render_menu(const Menu *m, int y)
{
    const int cx = GetScreenWidth() / 2.0f;           // le milieu de l'écran
    if (m->titre[0] != '\0') {                            // un titre ? ("" commence par le caractère de fin)
        DrawText(m->titre, cx - MeasureText(m->titre, 60) / 2, y, 60, RAYWHITE);
        y += 100;
    }
    for (int i = 0; i < m->n; i++) {
        const char *txt = m->choix[i];
        Color c = RAYWHITE;
        if (m->bientot[i]) {                              // pas encore disponible
            txt = TextFormat("%s (pas encore entraîné)", txt);
            c   = GRAY;
        }
        if (i == m->sel) {                                // le choix sélectionné
            txt = TextFormat("> %s <", txt);
            if (!m->bientot[i]) c = YELLOW;
        }
        DrawText(txt, cx - MeasureText(txt, 30) / 2, y, 30, c);
        y += 45;
    }
    const char *aide = "Haut / Bas : choisir     Entrée : valider     Échap : retour";
    DrawText(aide, cx - MeasureText(aide, 20) / 2, GetScreenHeight() - 40, 20, GRAY);
}

// Assombrit tout l'écran, derrière la pause et les résultats
void render_dim(void)
{
    DrawRectangle(0, 0, GetScreenWidth(), GetScreenHeight(), Fade(BLACK, 0.6f));
}

// L'écran de fin : le temps de chacun des n tours, et le total
void render_results(const Race *r, const char *circuit, int n)
{
    const int cx = GetScreenWidth() / 2;
    int y = 170;
    char buf[16];

    const char *titre = TextFormat("ARRIVÉE - %s", circuit);
    DrawText(titre, cx - MeasureText(titre, 50) / 2, y, 50, RAYWHITE);
    y += 90;

    float total = 0.0f;
    for (int i = 0; i < n; i++) {
        total += r->lap_times[i];                                              // ajouter ce tour au total
        format_time(r->lap_times[i], buf, sizeof buf);
        Color c = RAYWHITE;
        if (!r->lap_valid[i])                    c = RED;      // invalide
        else if (r->lap_times[i] == r->best_lap) c = PURPLE;   // le meilleur tour
        DrawText(TextFormat("Tour %d", i + 1), cx - 160, y, 30, c);
        DrawText(buf, cx, y, 30, c);
        if (!r->lap_valid[i]) DrawText("invalide", cx + 150, y + 6, 20, RED);
        y += 40;
    }
    format_time(total, buf, sizeof buf);
    DrawText("Total", cx - 160, y + 10, 30, YELLOW);
    DrawText(buf, cx, y + 10, 30, YELLOW);
}

// Le record centré à la hauteur y, en doré s'il vient d'être battu
void render_record(float record, bool nouveau, int y)
{
    if (record <= 0.0f) return;                           // aucun record
    char buf[16];
    format_time(record, buf, sizeof buf);
    const char *txt = TextFormat(nouveau ? "NOUVEAU RECORD : %s !" : "Record : %s", buf);
    DrawText(txt, (GetScreenWidth() - MeasureText(txt, 20)) / 2, y, 20, nouveau ? GOLD : LIGHTGRAY);
}

// ============================================================
//  8. DEBUG
// ============================================================

// Deux flèches depuis la voiture : la vitesse en bleu, l'accélération en noir
void render_car_debug(const Car *c)
{
    // 1. La vitesse : où elle sera dans 1 seconde si rien ne change
    Vec2 dans_1s = vec2_add(c->pos, c->vel);
    DrawLineEx(to_screen(c->pos), to_screen(dans_1s), 4.0f, SKYBLUE);

    // 2. L'accélération : la force divisée par la masse, vers l'avant de la voiture
    Vec2 avant = vec2_from_angle(c->heading);
    Vec2 b     = vec2_scale(avant, c->force / c->params.mass);
    Vec2 force = vec2_add(c->pos, b);
    DrawLineEx(to_screen(c->pos), to_screen(force), 2.0f, BLACK);
}

// Les points de contrôle du fichier, avec leur numéro (pratique pour dessiner un circuit)
void render_track_debug(const Track *t)
{
    for (int i = 0; i < t->ctrl_count; i++) {
        Vector2 p = to_screen(t->ctrl[i]);
        DrawCircleV(p, 6.0f, RED);
        DrawText(TextFormat("%d", i + 1), (int)p.x + 8, (int)p.y - 10, 20, YELLOW);
    }
}

// Les portes des checkpoints : la prochaine en jaune, les autres en bleu clair
void render_race_debug(const Track *t, const Race *r)
{
    float demi = t->width / 2.0f + RACE_GATE_MARGIN;
    for (int k = 0; k < r->cp_count; k++) {
        const TrackPoint *g = &t->pts[r->cp[k]];
        Color c = (k == r->next) ? YELLOW : Fade(SKYBLUE, 0.6f);
        DrawLineEx(bord(g, demi, -1.0f), bord(g, demi, +1.0f), (k == r->next) ? 6.0f : 3.0f, c);
    }
}

// Les rayons de la voiture : vert = loin du bord, orange = plus près, rouge = tout près
void render_rays(const Car *c, const float rays[SENSOR_RAYS])
{
    for (int i = 0; i < SENSOR_RAYS; i++) {
        Vec2 dir = vec2_from_angle(c->heading + sensors_ray_angle(i));
        Vec2 fin = vec2_add(c->pos, vec2_scale(dir, rays[i] * SENSOR_RANGE));    // là où le rayon s'est arrêté
        Color couleur = GREEN;
        if (rays[i] < 0.15f) couleur = ORANGE;
        if (rays[i] < 0.04f) couleur = RED;
        DrawLineEx(to_screen(c->pos), to_screen(fin), 2.0f, couleur);
        DrawCircleV(to_screen(fin), 5.0f, couleur);
    }
}

// Un trait violet de la voiture à la ligne centrale, et la direction de la piste à cet endroit
void render_progress(const Track *t, const Car *c, const Progress *p)
{
    const TrackPoint *q = &t->pts[p->i];
    Vec2 devant = vec2_add(q->pos, vec2_scale(q->tangent, 6.0f));      // 6 m plus loin, dans le sens de la piste
    DrawLineEx(to_screen(c->pos), to_screen(q->pos), 2.0f, MAGENTA);
    DrawLineEx(to_screen(q->pos), to_screen(devant), 4.0f, MAGENTA);
    DrawCircleV(to_screen(q->pos), 5.0f, MAGENTA);
}

// Les chiffres de l'IA en bas à gauche : la progression, puis les 4 entrées qui ne sont pas des rayons
void render_inputs(const float in[SENSOR_COUNT], const Progress *p, const Track *t)
{
    const char *noms[4] = { "Vitesse", "Glisse", "Rotation", "Angle" };
    const int   h = 22;                                    // hauteur d'une ligne
    int y = GetScreenHeight() - 6 * h - 10;

    DrawRectangle(5, y - 10, 330, 6 * h + 15, Fade(BLACK, 0.5f));
    DrawText(TextFormat("Position : %.0f / %.0f m", p->s, t->length), 15, y, 20, RAYWHITE);
    DrawText(TextFormat("Parcouru : %.0f m", p->total), 15, y + h, 20, RAYWHITE);
    for (int k = 0; k < 4; k++) {
        DrawText(TextFormat("%s : %+.2f", noms[k], in[SENSOR_RAYS + k]), 15, y + (k + 2) * h, 20, LIGHTGRAY);
    }
}

// Quand l'IA conduit : le numéro du cerveau et les mètres parcourus, en bas au milieu (numéro 0 : relu dans le fichier)
void render_ai(int numero, float total, bool sauve)
{
    const char *nom    = (numero == 0) ? "Cerveau sauvegardé" : TextFormat("Cerveau n° %d", numero);
    const char *txt    = TextFormat("%s : %d m%s", nom, (int)total, (sauve && numero != 0) ? "  (sauvegardé)" : "");
    const char *touche = "I : volant    N : suivant    S : sauvegarder    L : favori";
    int cx = GetScreenWidth() / 2;
    int y  = GetScreenHeight() - 80;
    DrawRectangle(cx - 300, y - 10, 600, 75, Fade(BLACK, 0.5f));
    DrawText(txt, cx - MeasureText(txt, 30) / 2, y, 30, YELLOW);
    DrawText(touche, cx - MeasureText(touche, 20) / 2, y + 36, 20, LIGHTGRAY);
}

// Le panneau de l'entraînement, en haut au milieu : la génération, et les scores de la précédente
void render_training(const Evolution *e, const History *h, const char *vitesse, bool sauve)
{
    int en_vie = 0;
    for (int i = 0; i < EVO_POP; i++) en_vie += e->pop[i].alive;      // true compte pour 1

    int x = GetScreenWidth() / 2 - 260;
    DrawRectangle(x, 5, 520, 95, Fade(BLACK, 0.5f));
    DrawText(TextFormat("GÉNÉRATION %d", e->generation), x + 15, 12, 30, YELLOW);
    DrawText(TextFormat("vitesse %s", vitesse), x + 380, 18, 20, RAYWHITE);
    DrawText(TextFormat("%d voitures roulent encore, %d s", en_vie, (int)e->time), x + 15, 48, 20, LIGHTGRAY);
    if (h->count > 0) {
        const Score *s = &h->pts[h->count - 1];                       // la dernière génération notée
        DrawText(TextFormat("Génération %d : meilleur %.0f, moyenne %.0f", h->count, s->best, s->mean), x + 15, 73, 20, RAYWHITE);
    }

    const char *touche = sauve ? "Champion sauvegardé !" : "ESPACE : vitesse    C : caméra    TAB : courbe    S : sauvegarder    ÉCHAP : menu";
    int w = MeasureText(touche, 20);
    int y = GetScreenHeight() - 35;
    DrawRectangle(GetScreenWidth() / 2 - w / 2 - 15, y - 8, w + 30, 36, Fade(BLACK, 0.5f));
    DrawText(touche, GetScreenWidth() / 2 - w / 2, y, 20, sauve ? YELLOW : LIGHTGRAY);
}

// Où dessiner le score v de la génération i ? La 1re à gauche, la dernière à droite, max en haut, min en bas
static Vector2 curve_point(Rectangle cadre, int i, int n, float v, float min, float max)
{
    return (Vector2){
        cadre.x + cadre.width  * i / (n - 1),
        cadre.y + cadre.height * (max - v) / (max - min),
    };
}

// La courbe d'apprentissage, en bas à gauche : le meilleur score de chaque génération en jaune, la moyenne en bleu
void render_curve(const History *h)
{
    int n = h->count;
    if (n < 2) return;                                                // il faut deux points pour faire un trait

    // 1. Le plus petit et le plus grand score : ils donnent l'échelle
    float min = 0.0f, max = 1.0f;
    for (int i = 0; i < n; i++) {
        if (h->pts[i].mean < min) min = h->pts[i].mean;
        if (h->pts[i].best > max) max = h->pts[i].best;
    }

    // 2. Le fond, les légendes et la ligne du zéro
    Rectangle cadre = { 20, GetScreenHeight() - 200, 260, 120 };      // x, y, largeur, hauteur
    DrawRectangle(cadre.x - 10, cadre.y - 35, cadre.width + 20, cadre.height + 45, Fade(BLACK, 0.6f));
    DrawText(TextFormat("meilleur %.0f", max), cadre.x, cadre.y - 28, 20, YELLOW);
    DrawText("moyenne", cadre.x + 175, cadre.y - 28, 20, SKYBLUE);
    DrawLineV(curve_point(cadre, 0, n, 0.0f, min, max), curve_point(cadre, n - 1, n, 0.0f, min, max), GRAY);

    // 3. Les deux courbes : un trait entre chaque génération et la suivante
    int pas = 1 + n / 500;                                            // très long entraînement : on saute des générations
    for (int i = pas; i < n; i += pas) {
        const Score *a = &h->pts[i - pas], *b = &h->pts[i];
        DrawLineEx(curve_point(cadre, i - pas, n, a->mean, min, max), curve_point(cadre, i, n, b->mean, min, max), 2.0f, SKYBLUE);
        DrawLineEx(curve_point(cadre, i - pas, n, a->best, min, max), curve_point(cadre, i, n, b->best, min, max), 2.0f, YELLOW);
    }
}




