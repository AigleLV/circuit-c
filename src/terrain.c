#include <math.h>
#include <stdlib.h>
#include "terrain.h"

// ============================================================
//  RÉGLAGES DES SURFACES
// ============================================================

// Ce que chaque surface fait aux pneus
typedef struct {
    float grip;     // multiplie l'adhérence des pneus (1 = asphalte)
    float resist;   // freine la voiture : N par m/s de vitesse
} SurfaceInfo;

static const SurfaceInfo SURFACES[] = {
    [SURF_ASPHALT] = { 1.0f,    0.0f },
    [SURF_CURB]    = { 0.9f,   15.0f },
    [SURF_GRASS]   = { 0.5f,  120.0f },
    [SURF_SAND]    = { 0.6f, 1000.0f },
    [SURF_WALL]    = { 1.0f,    0.0f },   // le choc est géré par terrain_collide
};

#define WALL_BOUNCE   0.3f   // part de la vitesse rendue par le mur (0 = colle, 1 = balle magique)
#define WALL_FRICTION 0.8f   // part de la vitesse gardée le long du mur

// ============================================================
//  OUTILS
// ============================================================

// Distance entre le point p et le segment [a, b]
static float dist_point_segment(Vec2 p, Vec2 a, Vec2 b)
{
    Vec2  ab = vec2_sub(b, a);
    Vec2  ap = vec2_sub(p, a);
    float l2 = vec2_dot(ab, ab);                 // longueur du segment, au carré
    if (l2 < 1e-9f) return vec2_len(ap);         // segment de longueur nulle
    float k = vec2_dot(ap, ab) / l2;             // où tombe p : 0 = en face de a, 1 = en face de b
    if (k < 0.0f) k = 0.0f;                      // pas moins que 0
    if (k > 1.0f) k = 1.0f;                      // pas plus que 1
    Vec2 proche = vec2_add(a, vec2_scale(ab, k)); // le point du segment le plus proche de p
    return vec2_len(vec2_sub(p, proche));
}

// Le centre de la case (x, y), en mètres
static Vec2 cell_center(const Terrain *t, int x, int y)
{
    return (Vec2){ t->origin.x + (x + 0.5f) * TERRAIN_CELL,
                   t->origin.y + (y + 0.5f) * TERRAIN_CELL };
}

// ============================================================
//  CONSTRUIRE ET LIBÉRER
// ============================================================

// Remplit la grille autour d'un circuit : asphalte, vibreurs, herbe, sable, murs. false si plus de mémoire
bool terrain_build(Terrain *t, const Track *tr)
{
    // 1. Le rectangle qui contient la piste, plus la marge
    float xmin = 1e9f, ymin = 1e9f, xmax = -1e9f, ymax = -1e9f;
    for (int i = 0; i < tr->count; i++) {
        Vec2 p = tr->pts[i].pos;
        xmin = fminf(xmin, p.x);  xmax = fmaxf(xmax, p.x);
        ymin = fminf(ymin, p.y);  ymax = fmaxf(ymax, p.y);
    }
    float bord = tr->width / 2.0f + TERRAIN_MARGIN;
    t->origin = (Vec2){ xmin - bord, ymin - bord };
    t->w = (int)ceilf((xmax - xmin + 2.0f * bord) / TERRAIN_CELL);
    t->h = (int)ceilf((ymax - ymin + 2.0f * bord) / TERRAIN_CELL);
    int n = t->w * t->h;

    // 2. Deux tableaux : la grille (gardée) et les distances (temporaire)
    t->cells = malloc(n * sizeof *t->cells);
    float *dist = malloc(n * sizeof *dist);
    if (t->cells == NULL || dist == NULL) {
        free(dist);
        terrain_free(t);
        return false;
    }
    for (int i = 0; i < n; i++) dist[i] = 1e9f;      // « très loin » partout : 1e9f

    // 3. Chaque segment de la ligne centrale met à jour les cases proches de lui
    float portee = tr->width / 2.0f + CURB_WIDTH + TERRAIN_CELL;   // au-delà : de l'herbe
    for (int i = 0; i < tr->count; i++) {
        Vec2 a = tr->pts[i].pos;
        Vec2 b = tr->pts[(i + 1) % tr->count].pos;
        // le rectangle de cases autour du segment
        int x0 = (int)floorf((fminf(a.x, b.x) - portee - t->origin.x) / TERRAIN_CELL);
        int x1 = (int)floorf((fmaxf(a.x, b.x) + portee - t->origin.x) / TERRAIN_CELL);
        int y0 = (int)floorf((fminf(a.y, b.y) - portee - t->origin.y) / TERRAIN_CELL);
        int y1 = (int)floorf((fmaxf(a.y, b.y) + portee - t->origin.y) / TERRAIN_CELL);
        if (x0 < 0) x0 = 0;                           // on ne sort jamais du tableau
        if (y0 < 0) y0 = 0;
        if (x1 > t->w - 1) x1 = t->w - 1;
        if (y1 > t->h - 1) y1 = t->h - 1;
        for (int y = y0; y <= y1; y++) {
            for (int x = x0; x <= x1; x++) {
                float d = dist_point_segment(cell_center(t, x, y), a, b);
                if (d < dist[y * t->w + x]) dist[y * t->w + x] = d;                              // garder la plus petite distance
            }
        }
    }

    // 4. La surface de chaque case, d'après sa distance
    int mur = (int)ceilf(WALL_WIDTH / TERRAIN_CELL);  // épaisseur du mur, en cases
    for (int y = 0; y < t->h; y++) {
        for (int x = 0; x < t->w; x++) {
            float   d = dist[y * t->w + x];
            Surface s;
            if (x < mur || y < mur || x >= t->w - mur || y >= t->h - mur) s = SURF_WALL;  // près d'un des 4 bords
            else if (d < tr->width / 2.0f) s = SURF_ASPHALT;
            else if (d < tr->width / 2.0f + CURB_WIDTH)  s = SURF_CURB;
            else s = SURF_GRASS;
            t->cells[y * t->w + x] = s;
        }
    }

    // 5. Les bacs à sable, par-dessus l'herbe seulement
    for (int k = 0; k < tr->sand_count; k++) {
        SandZone z = tr->sand[k];
        for (int y = 0; y < t->h; y++) {
            for (int x = 0; x < t->w; x++) {
                if (t->cells[y * t->w + x] == SURF_GRASS && vec2_len(vec2_sub(cell_center(t, x, y), z.center)) < z.radius) {  // dans le cercle ?
                    t->cells[y * t->w + x] = SURF_SAND;
                }
            }
        }
    }

    free(dist);                                              // le tableau temporaire ne sert plus
    return true;
}

// Un parking : de l'asphalte partout, et des murs autour. Le point (0, 0) est au milieu
bool terrain_build_parking(Terrain *t, float largeur, float hauteur)
{
    t->origin = (Vec2){ -largeur / 2.0f, -hauteur / 2.0f };      // le coin haut-gauche
    t->w = (int)ceilf(largeur / TERRAIN_CELL);
    t->h = (int)ceilf(hauteur / TERRAIN_CELL);
    t->cells = malloc(t->w * t->h * sizeof *t->cells);
    if (t->cells == NULL) {
        terrain_free(t);
        return false;
    }

    int mur = (int)ceilf(WALL_WIDTH / TERRAIN_CELL);             // épaisseur du mur, en cases
    for (int y = 0; y < t->h; y++) {
        for (int x = 0; x < t->w; x++) {
            bool au_bord = x < mur || y < mur || x >= t->w - mur || y >= t->h - mur;
            t->cells[y * t->w + x] = au_bord ? SURF_WALL : SURF_ASPHALT;
        }
    }
    return true;
}

// Rend la mémoire de la grille
void terrain_free(Terrain *t)
{
    free(t->cells);
    t->cells = NULL;
    t->w = t->h = 0;
}

// ============================================================
//  LIRE LE SOL
// ============================================================

// La surface à cet endroit (un mur si on est hors de la grille)
Surface terrain_at(const Terrain *t, Vec2 pos)
{
    int x = (int)floorf((pos.x - t->origin.x) / TERRAIN_CELL);
    int y = (int)floorf((pos.y - t->origin.y) / TERRAIN_CELL);
    if (x < 0 || y < 0 || x >= t->w || y >= t->h) return SURF_WALL;   // hors de la grille
    return t->cells[y * t->w + x];
}

// Cette surface fait-elle partie de la piste ?
bool surface_on_track(Surface s)
{
    return s == SURF_ASPHALT || s == SURF_CURB;           // l'asphalte ou un vibreur
}

// Le nom d'une surface, pour l'afficher
const char *surface_name(Surface s)
{
    switch (s) {
        case SURF_ASPHALT: return "asphalte";
        case SURF_CURB:    return "vibreur";
        case SURF_GRASS:   return "herbe";
        case SURF_SAND:    return "sable";
        case SURF_WALL:    return "mur";
    }
    return "?";
}

// ============================================================
//  EFFET SUR LA VOITURE
// ============================================================

// Regarde le sol sous les 4 roues, et donne à la voiture son adhérence et son frein
void terrain_sense(const Terrain *t, Car *c)
{
    Vec2 roues[4];
    car_wheels(c, roues);
    SurfaceInfo s[4];
    for (int i = 0; i < 4; i++) s[i] = SURFACES[terrain_at(t, roues[i])];

    c->ground_grip_front = (s[0].grip + s[1].grip) / 2.0f;
    c->ground_grip_rear  = (s[2].grip + s[3].grip) / 2.0f;
    c->ground_resist     = (s[0].resist + s[1].resist + s[2].resist + s[3].resist) / 4.0f;
}

// Repousse la voiture hors des murs, avec un rebond. true s'il y a eu un choc
bool terrain_collide(const Terrain *t, Car *c)
{
    // 1. Les faces intérieures des 4 murs, en mètres
    float mur    = ceilf(WALL_WIDTH / TERRAIN_CELL) * TERRAIN_CELL;   // épaisseur réelle (2 cases)
    float gauche = t->origin.x + mur;
    float haut   = t->origin.y + mur;
    float droite = t->origin.x + t->w * TERRAIN_CELL - mur;
    float bas    = t->origin.y + t->h * TERRAIN_CELL - mur;

    // 2. De combien repousser la voiture pour qu'aucun coin ne reste dans un mur ?
    Vec2 coins[4];
    car_corners(c, coins);
    float dx = 0.0f, dy = 0.0f;
    for (int i = 0; i < 4; i++) {
        if (coins[i].x < gauche) dx = fmaxf(dx, gauche - coins[i].x);   // vers la droite (dx > 0)
        if (coins[i].x > droite) dx = fminf(dx, droite - coins[i].x);   // vers la gauche (dx < 0)
        if (coins[i].y < haut) dy = fmaxf(dy, haut - coins[i].y);   // mur du haut : vers le bas
        if (coins[i].y > bas) dy = fminf(dy, bas - coins[i].y);   // mur du bas : vers le haut
    }
    if (dx == 0 && dy == 0) return false;                          // aucun coin dans un mur

    // 3. On la sort du mur
    c->pos.x += dx;
    c->pos.y += dy;

    // 4. La vitesse : rebond amorti, et frottement le long du mur
    if (dx != 0.0f && c->vel.x * dx < 0.0f) {                        // elle fonçait dans un mur vertical
        c->vel.x = -WALL_BOUNCE * c->vel.x;        // rebond : sens inverse, et seulement 30 %
        c->vel.y *= WALL_FRICTION;                  // frottement : on garde 80 %
    }

    if (dy != 0.0f && c->vel.y * dy < 0.0f) {                        // elle fonçait dans un mur horizontal
        c->vel.y = -WALL_BOUNCE * c->vel.y;         // rebond : sens inverse, et seulement 30 %
        c->vel.x *= WALL_FRICTION;                  // frottement : on garde 80 %
    }
    
    c->yaw_rate *= 0.5f;                            // le choc calme la rotation
    return true;
}
