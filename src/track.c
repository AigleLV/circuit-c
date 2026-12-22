#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include "track.h"
#include <math.h>      // ceilf

#define SAMPLE_STEP 1.0f   // un point tous les ~1 m

// ============================================================
//  CONSTRUIRE LA PISTE
// ============================================================

// Ajoute un point de contrôle, en agrandissant le tableau si besoin
static bool push_ctrl(Track *t, Vec2 p)
{
    if (t->ctrl_count == t->ctrl_cap) {                // plus de place : on agrandit
        int   new_cap = (t->ctrl_cap == 0) ? 8 : t->ctrl_cap * 2;   // 8 la première fois, puis le double
        Vec2 *tmp     = realloc(t->ctrl, new_cap * sizeof *tmp);
        if (tmp == NULL) return false;
        t->ctrl     = tmp;
        t->ctrl_cap = new_cap;
    }
    t->ctrl[t->ctrl_count++] = p;                                               // ranger p, et compter un point de plus
    return true;
}

// Spline de Catmull-Rom : la courbe entre p1 et p2, guidée par leurs voisins p0 et p3.
// u va de 0 (on est sur p1) à 1 (on est sur p2).
static Vec2 catmull_rom(Vec2 p0, Vec2 p1, Vec2 p2, Vec2 p3, float u)
{
    float u2 = u * u;
    float u3 = u2 * u;
    Vec2 r;
    r.x = 0.5f * (2.0f * p1.x
                 + (-p0.x + p2.x) * u
                 + (2.0f * p0.x - 5.0f * p1.x + 4.0f * p2.x - p3.x) * u2
                 + (-p0.x + 3.0f * p1.x - 3.0f * p2.x + p3.x) * u3);
    r.y = 0.5f * (2.0f * p1.y
                 + (-p0.y + p2.y) * u
                 + (2.0f * p0.y - 5.0f * p1.y + 4.0f * p2.y - p3.y) * u2
                 + (-p0.y + 3.0f * p1.y - 3.0f * p2.y + p3.y) * u3);
    return r;
}

// Nombre de morceaux de ~1 m pour aller de a à b (au moins 1)
static int nb_pas(Vec2 a, Vec2 b)
{
    int pas = (int)ceilf(vec2_len(vec2_sub(b, a)) / SAMPLE_STEP);    // longueur du tronçon a → b
    return (pas < 1) ? 1 : pas;
}

// Calcule la ligne centrale à partir des points de contrôle : un point tous les ~1 m,
// avec sa direction et sa distance depuis le départ. false si plus de mémoire
static bool build_centerline(Track *t)
{
    int n = t->ctrl_count;

    // 1. Compter les points, pour réserver la mémoire en une seule fois
    int total = 0;
    for (int i = 0; i < n; i++) {
        total += nb_pas(t->ctrl[i], t->ctrl[(i + 1) % n]);       // du point i au suivant (le dernier rejoint le premier)
    }
    t->pts = malloc(total * sizeof *t->pts);
    if (t->pts == NULL) return false;
    t->count = total;

    // 2. Calculer les positions, tronçon par tronçon
    int k = 0;                                  // prochaine case libre dans t->pts
    for (int i = 0; i < n; i++) {
        Vec2 p0 = t->ctrl[(i - 1 + n) % n];                 // le voisin d'avant
        Vec2 p1 = t->ctrl[i];                   // début du tronçon
        Vec2 p2 = t->ctrl[(i + 1) % n];                 // fin du tronçon
        Vec2 p3 = t->ctrl[(i + 2) % n];                 // le voisin d'après
        int pas = nb_pas(p1, p2);
        for (int j = 0; j < pas; j++) {
            t->pts[k++].pos = catmull_rom(p0, p1, p2, p3, (float)j / pas);
        }
    }

    // 3. Tangente, normale et distance depuis le départ
    float s = 0.0f;
    for (int i = 0; i < total; i++) {
        Vec2 suivant   = t->pts[(i + 1) % total].pos;
        Vec2 precedent = t->pts[(i - 1 + total) % total].pos;
        Vec2 tan       = vec2_normalize(vec2_sub(suivant, precedent));
        t->pts[i].tangent = tan;
        t->pts[i].normal  = (Vec2){ -tan.y, tan.x };
        t->pts[i].s       = s;
        s += vec2_len(vec2_sub(suivant, t->pts[i].pos));   // distance jusqu'au point suivant
    }
    t->length = s;                            // longueur d'un tour complet
    return true;
}

// ============================================================
//  CHARGER ET LIBÉRER
// ============================================================

// Lit un circuit dans un fichier. false en cas d'erreur (message affiché)
bool track_load(Track *t, const char *path)
{
    *t = (Track){ 0 };                 // tout à zéro : pointeurs à NULL, compteurs à 0
    strcpy(t->name, "Sans nom");

    FILE *f = fopen(path, "r");
    if (f == NULL) {
        fprintf(stderr, "Erreur : impossible d'ouvrir %s\n", path);
        return false;
    }

    char ligne[256];
    int  num = 0;                      // numéro de ligne, pour les messages d'erreur
    bool ok  = true;

    while (ok && fgets(ligne, sizeof ligne, f) != NULL) {
        num++;
        ligne[strcspn(ligne, "\n")] = '\0';            // on enlève le retour à la ligne
        char *diese = strchr(ligne, '#');
        if (diese != NULL) *diese = '\0';                // on coupe le commentaire

        char mot[32];
        if (sscanf(ligne, "%31s", mot) != 1) continue; // ligne vide : on passe à la suivante

        float x, y, r;
        if (strcmp(mot, "name") == 0) {
            if (sscanf(ligne, "%*s %63s", t->name) != 1) ok = false;
        } else if (strcmp(mot, "width") == 0) {
            if (sscanf(ligne, "%*s %f", &t->width) != 1 || t->width <= 0.0f) ok = false;
        } else if (strcmp(mot, "point") == 0) {
            if (sscanf(ligne, "%*s %f %f", &x, &y) != 2) ok = false;
            else if (!push_ctrl(t, (Vec2){ x, y })) ok = false;
        } else if (strcmp(mot, "sand") == 0) {
            if (sscanf(ligne, "%*s %f %f %f", &x, &y, &r) != 3 || r <= 0.0f) ok = false;
            else if (t->sand_count == TRACK_MAX_SAND) ok = false;      // le tableau est déjà plein
            else t->sand[t->sand_count++] = (SandZone){ { x, y }, r };
        } else {
            ok = false;                                // mot inconnu : c'est une erreur 
        }
        if (!ok) fprintf(stderr, "Erreur : %s, ligne %d : %s\n", path, num, ligne);
    }
    fclose(f);

    if (ok && t->width <= 0.0f) {
        fprintf(stderr, "Erreur : %s : il manque la largeur (width)\n", path);
        ok = false;
    }
    if (ok && t->ctrl_count < 4) {
        fprintf(stderr, "Erreur : %s : il faut au moins 4 points (il y en a %d)\n", path, t->ctrl_count);
        ok = false;
    }
    if (ok && !build_centerline(t)) {
        fprintf(stderr, "Erreur : %s : plus de mémoire\n", path);
        ok = false;
    }
    
    if (!ok) track_free(t);            // en cas d'erreur, on ne laisse rien traîner
    return ok;
}

// Rend la mémoire du circuit
void track_free(Track *t)
{
    free(t->ctrl);                     // libérer les deux tableaux
    free(t->pts);
    t->ctrl = NULL;                    // remettre les pointeurs à NULL
    t->pts  = NULL;
    t->ctrl_count = t->ctrl_cap = t->count = 0;
}
